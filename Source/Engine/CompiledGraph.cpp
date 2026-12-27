#include "Engine/CompiledGraph.h"
#include "Engine/Port.h"
#include "juce_audio_basics/juce_audio_basics.h"

#include <algorithm>
#include <cstddef>
#include <queue>
#include <unordered_map>
#include <vector>

void CompiledGraph::allocatePortStorage(PortStorage& storage, int numChannels, int maxBlockSize)
{
    storage.channels.resize(static_cast<std::size_t>(numChannels));
    storage.readPtrs.resize(static_cast<std::size_t>(numChannels));
    storage.writePtrs.resize(static_cast<std::size_t>(numChannels));

    for (int ch = 0; ch < numChannels; ++ch)
        storage.channels[static_cast<std::size_t>(ch)].samples.assign(
            static_cast<std::size_t>(maxBlockSize), 0.0f);
}

void CompiledGraph::bindPortStorage(PortStorage& storage)
{
    for (std::size_t ch = 0; ch < storage.channels.size(); ++ch)
    {
        float* samples = storage.channels[ch].samples.data();
        storage.writePtrs[ch] = samples;
        storage.readPtrs[ch] = samples;
    }
}

bool CompiledGraph::compile(const ModularGraph& graph,
                            [[maybe_unused]] double sampleRate,
                            int maxBlockSize)
{

    nodesInOrder_.clear();
    silence_ = {};
    maxBlockSize_ = maxBlockSize;
    outputNodeIndex_ = -1;

    if (maxBlockSize <= 0)
        return false;

    if (graph.moduleIds().empty())
        return true;

    std::vector<Node> nodes;
    std::unordered_map<int, int> indexById;

    for (int id : graph.moduleIds())
    {
        Module* module = const_cast<Module*>(graph.findModule(id));
        if (module == nullptr)
            return false;

        Node node;
        node.module = module;
        node.inputs.resize(static_cast<std::size_t>(module->numInputs()));
        node.outputs.resize(static_cast<std::size_t>(module->numOutputs()));
        node.outputStorage.resize(static_cast<std::size_t>(module->numOutputs()));

        for (int port = 0; port < module->numOutputs(); ++port)
        {
            const int numChannels = module->outputs()[port].numChannels;
            if (numChannels == 0)
                return false;

            allocatePortStorage(
                node.outputStorage[static_cast<std::size_t>(port)], numChannels, maxBlockSize);
        }

        indexById[id] = static_cast<int>(nodes.size());
        nodes.push_back(std::move(node));
    }

    const int nodeCount = static_cast<int>(nodes.size());
    std::vector<int> incoming(static_cast<std::size_t>(nodeCount), 0);
    std::vector<std::vector<int>> outgoing(static_cast<std::size_t>(nodeCount));

    for (const Connection& connection : graph.connections())
    {
        const auto sourceIt = indexById.find(connection.sourceModuleId);
        const auto destIt = indexById.find(connection.destModuleId);

        if (sourceIt == indexById.end() || destIt == indexById.end())
            return false;

        outgoing[static_cast<std::size_t>(sourceIt->second)].push_back(destIt->second);
        incoming[static_cast<std::size_t>(destIt->second)] += 1;
    }

    std::queue<int> ready;
    for (int i = 0; i < nodeCount; ++i)
        if (incoming[static_cast<std::size_t>(i)] == 0)
            ready.push(i);

    std::vector<int> order;
    order.reserve(static_cast<std::size_t>(nodeCount));

    while (!ready.empty())
    {
        const int index = ready.front();
        ready.pop();
        order.push_back(index);

        for (int destIndex : outgoing[static_cast<std::size_t>(index)])
        {
            incoming[static_cast<std::size_t>(destIndex)] -= 1;
            if (incoming[static_cast<std::size_t>(destIndex)] == 0)
                ready.push(destIndex);
        }
    }

    if (static_cast<int>(order.size()) != nodeCount)
        return false;

    nodesInOrder_.reserve(static_cast<std::size_t>(nodeCount));
    for (int index : order)
        nodesInOrder_.push_back(std::move(nodes[static_cast<std::size_t>(index)]));

    int hostOutputCount = 0;

    for (int i = 0; i < (int) nodesInOrder_.size(); ++i)
    {
        if (nodesInOrder_[(size_t) i].module->hostOutputChannelCount() <= 0)
            continue;
        ++hostOutputCount;
        if (outputNodeIndex_ < 0)
            outputNodeIndex_ = i;
    }
    if (hostOutputCount > 1)
        return false;

    int maxInputChannels = 1;

    for (Node& node : nodesInOrder_)
    {
        for (int port = 0; port < node.module->numInputs(); ++port)
            maxInputChannels = std::max(maxInputChannels, node.module->inputs()[port].numChannels);

        for (int port = 0; port < node.module->numOutputs(); ++port)
            bindPortStorage(node.outputStorage[static_cast<std::size_t>(port)]);
    }

    allocatePortStorage(silence_, maxInputChannels, maxBlockSize);
    bindPortStorage(silence_);

    std::unordered_map<int, int> compiledIndexById;
    for (int i = 0; i < static_cast<int>(nodesInOrder_.size()); ++i)
    {
        for (int id : graph.moduleIds())
        {
            if (graph.findModule(id) == nodesInOrder_[static_cast<std::size_t>(i)].module)
            {
                compiledIndexById[id] = i;
                break;
            }
        }
    }

    for (Node& node : nodesInOrder_)
    {
        for (int port = 0; port < node.module->numInputs(); ++port)
        {
            InputPortBuffer& input = node.inputs[static_cast<std::size_t>(port)];
            input.connected = false;
            input.numChannels = node.module->inputs()[port].numChannels;
            input.channels = silence_.readPtrs.data();
        }

        for (int port = 0; port < node.module->numOutputs(); ++port)
        {
            OutputPortBuffer& output = node.outputs[static_cast<std::size_t>(port)];
            PortStorage& storage = node.outputStorage[static_cast<std::size_t>(port)];
            output.numChannels = node.module->outputs()[port].numChannels;
            output.channels = storage.writePtrs.data();
        }
    }

    for (const Connection& connection : graph.connections())
    {
        Node& source =
            nodesInOrder_[static_cast<std::size_t>(compiledIndexById[connection.sourceModuleId])];
        Node& dest =
            nodesInOrder_[static_cast<std::size_t>(compiledIndexById[connection.destModuleId])];

        InputPortBuffer& input = dest.inputs[static_cast<std::size_t>(connection.destPortIndex)];
        PortStorage& sourceStorage =
            source.outputStorage[static_cast<std::size_t>(connection.sourcePortIndex)];

        input.connected = true;
        input.numChannels = source.module->outputs()[connection.sourcePortIndex].numChannels;
        input.channels = sourceStorage.readPtrs.data();
    }

    for (Node& node : nodesInOrder_)
    {
        node.context.inputs = node.inputs.data();
        node.context.outputs = node.outputs.data();
        node.context.numInputs = node.module->numInputs();
        node.context.numOutputs = node.module->numOutputs();
        node.context.numSamples = 0;
    }

    return true;
}

void CompiledGraph::process(int numSamples)
{
    if (numSamples <= 0 || numSamples > maxBlockSize_)
        return;

    for (Node& node : nodesInOrder_)
    {
        node.context.numSamples = numSamples;
        node.module->process(node.context);
    }
}

void CompiledGraph::copyOutputToBuffer(juce::AudioBuffer<float>& hostBuffer, int numSamples) const
{
    hostBuffer.clear();
    if (outputNodeIndex_ < 0)
        return;

    const Node& outputNode = nodesInOrder_[(size_t) outputNodeIndex_];
    const int channelsToCopy =
        std::min(hostBuffer.getNumChannels(), static_cast<int>(outputNode.outputs.size()));

    for (int ch = 0; ch < channelsToCopy; ++ch)
    {
        const float* src = outputNode.outputs[(size_t) ch].channels[0];
        float* dst = hostBuffer.getWritePointer(ch);
        std::copy(src, src + numSamples, dst);
    }
}
