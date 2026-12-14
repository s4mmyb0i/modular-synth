#pragma once

#include "Engine/ModularGraph.h"
#include <vector>

struct ChannelBuffer
{
    std::vector<float> samples;
};

struct PortStorage
{
    std::vector<ChannelBuffer> channels;
    std::vector<float*> writePtrs;
    std::vector<const float*> readPtrs;
};

class CompiledGraph
{
public:
    bool compile(const ModularGraph& graph, double sampleRate, int maxBlockSize);
    void process(int numSamples);

private:
    struct Node
    {
        Module* module = nullptr;
        AudioProcessContext context;
        std::vector<InputPortBuffer> inputs;
        std::vector<OutputPortBuffer> outputs;
        std::vector<PortStorage> outputStorage;
    };

    void allocatePortStorage(PortStorage& storage, int numChannels, int maxBlockSize);
    void bindPortStorage(PortStorage& storage);

    std::vector<Node> nodesInOrder_;
    PortStorage silence_;
    int maxBlockSize_ = 0;
};
