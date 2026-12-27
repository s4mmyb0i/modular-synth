#include "PluginProcessor.h"
#include "PluginEditor.h"

#include "Modules/ModuleRegistry.h"
#include "Modules/Output.h"

#include "juce_audio_basics/juce_audio_basics.h"
#include <algorithm>
#include <atomic>
#include <memory>

//==============================================================================
ModularSynthProcessor::ModularSynthProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    modularGraph_.addModule(std::make_unique<Output>());
}

ModularSynthProcessor::~ModularSynthProcessor() {}

bool ModularSynthProcessor::setModuleParameter(int moduleId, int paramIndex, float value)
{
    if (Module* module = modularGraph_.findModule(moduleId))
        return module->setParameter(paramIndex, value);

    return false;
}

bool ModularSynthProcessor::getModuleParameter(int moduleId, int paramIndex, float& value) const
{
    if (const Module* module = modularGraph_.findModule(moduleId))
        return module->getParameter(paramIndex, value);

    return false;
}

bool ModularSynthProcessor::setModuleParameter(int moduleId, const char* paramId, float value)
{
    if (Module* module = modularGraph_.findModule(moduleId))
        return module->setParameter(paramId, value);

    return false;
}

bool ModularSynthProcessor::getModuleParameter(int moduleId,
                                               const char* paramId,
                                               float& value) const
{
    if (const Module* module = modularGraph_.findModule(moduleId))
        return module->getParameter(paramId, value);

    return false;
}

void ModularSynthProcessor::recompileGraph()
{
    if (!isPrepared_)
        return;

    reclaimRetiredModules();

    auto next = std::make_shared<CompiledGraph>();
    if (!next->compile(modularGraph_, sampleRate_, blockSize_))
        return;

    auto previous = std::atomic_load_explicit(&compiledGraph_, std::memory_order_acquire);
    std::atomic_store_explicit(&compiledGraph_, std::move(next), std::memory_order_release);

    if (previous != nullptr)
        retiredGraphs_.push_back(std::move(previous));

    for (auto& module : pendingRetiredModules_)
        retiredModules_.push_back(std::move(module));
    pendingRetiredModules_.clear();

    reclaimRetiredModules();
}

void ModularSynthProcessor::reclaimRetiredModules()
{
    std::erase_if(retiredGraphs_,
                  [](const std::shared_ptr<CompiledGraph>& graph)
                  { return graph == nullptr || graph.use_count() == 1; });

    if (retiredGraphs_.empty())
        retiredModules_.clear();
}

int ModularSynthProcessor::addModuleByTypeId(const juce::String& typeId)
{
    const std::string typeIdUtf8 = typeId.toStdString();
    std::unique_ptr<Module> module = ModuleRegistry::create(typeIdUtf8.c_str());
    if (module == nullptr)
        return -1;

    if (module->hostOutputChannelCount() > 0)
    {
        for (int moduleId : modularGraph_.moduleIds())
            if (const Module* existing = modularGraph_.findModule(moduleId))
                if (existing->hostOutputChannelCount() > 0)
                    return -1;
    }

    if (isPrepared_)
        module->prepare(sampleRate_, blockSize_);

    const int moduleId = modularGraph_.addModule(std::move(module));
    recompileGraph();
    return moduleId;
}

bool ModularSynthProcessor::removeModule(int moduleId)
{
    if (const Module* module = modularGraph_.findModule(moduleId))
        if (module->hostOutputChannelCount() > 0)
            return false;

    auto removed = modularGraph_.removeModule(moduleId);
    if (removed == nullptr)
        return false;

    pendingRetiredModules_.push_back(std::move(removed));
    recompileGraph();
    return true;
}

bool ModularSynthProcessor::connectModules(const Connection& connection)
{
    if (!modularGraph_.connect(connection))
        return false;

    recompileGraph();
    return true;
}

bool ModularSynthProcessor::disconnectModules(const Connection& connection)
{
    if (!modularGraph_.disconnect(connection))
        return false;

    recompileGraph();
    return true;
}

bool ModularSynthProcessor::disconnectInput(int destModuleId, int destPortIndex)
{
    const std::vector<Connection> connections = modularGraph_.connections();
    for (const Connection& connection : connections)
    {
        if (connection.destModuleId == destModuleId && connection.destPortIndex == destPortIndex)
            return disconnectModules(connection);
    }

    return false;
}

//==============================================================================
const juce::String ModularSynthProcessor::getName() const
{
    return JucePlugin_Name;
}

bool ModularSynthProcessor::acceptsMidi() const
{
    return true;
}

bool ModularSynthProcessor::producesMidi() const
{
    return false;
}

bool ModularSynthProcessor::isMidiEffect() const
{
    return false;
}

double ModularSynthProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int ModularSynthProcessor::getNumPrograms()
{
    return 1; // NB: some hosts don't cope very well if you tell them there are 0
              // programs, so this should be at least 1, even if you're not really
              // implementing programs.
}

int ModularSynthProcessor::getCurrentProgram()
{
    return 0;
}

void ModularSynthProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String ModularSynthProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void ModularSynthProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

//==============================================================================
void ModularSynthProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    sampleRate_ = sampleRate;
    blockSize_ = samplesPerBlock;
    isPrepared_ = true;
    modularGraph_.prepare(sampleRate_, blockSize_);
    recompileGraph();
}

void ModularSynthProcessor::releaseResources()
{
    isPrepared_ = false;

    auto previous = std::atomic_load_explicit(&compiledGraph_, std::memory_order_acquire);
    std::atomic_store_explicit(
        &compiledGraph_, std::shared_ptr<CompiledGraph>{}, std::memory_order_release);

    if (previous != nullptr)
        retiredGraphs_.push_back(std::move(previous));

    for (auto& module : pendingRetiredModules_)
        retiredModules_.push_back(std::move(module));
    pendingRetiredModules_.clear();

    reclaimRetiredModules();
}

bool ModularSynthProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.

    const int outputChannels = layouts.getMainOutputChannelSet().size();

    if (outputChannels < 1 || outputChannels > 8)
        return false;

    return true;
}

void ModularSynthProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto snapshot = std::atomic_load_explicit(&compiledGraph_, std::memory_order_acquire);
    if (snapshot == nullptr)
    {
        buffer.clear();
        return;
    }

    const int numSamples = buffer.getNumSamples();
    snapshot->process(numSamples);
    snapshot->copyOutputToBuffer(buffer, numSamples);
}

//==============================================================================
bool ModularSynthProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* ModularSynthProcessor::createEditor()
{
    return new ModularSynthEditor(*this);
}

//==============================================================================
void ModularSynthProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    juce::ignoreUnused(destData);
}

void ModularSynthProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory
    // block, whose contents will have been created by the getStateInformation()
    // call.
    juce::ignoreUnused(data, sizeInBytes);
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ModularSynthProcessor();
}
