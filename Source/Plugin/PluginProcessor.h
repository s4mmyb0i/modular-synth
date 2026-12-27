#pragma once

#include "Engine/CompiledGraph.h"
#include "Engine/Connection.h"
#include "Engine/ModularGraph.h"
#include "Engine/Module.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>

//==============================================================================
class ModularSynthProcessor final : public juce::AudioProcessor
{
public:
    //==============================================================================
    ModularSynthProcessor();
    ~ModularSynthProcessor() override;

    //==============================================================================
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    //==============================================================================
    ModularGraph& getModularGraph() noexcept
    {
        return modularGraph_;
    }

    const ModularGraph& getModularGraph() const noexcept
    {
        return modularGraph_;
    }

    bool setModuleParameter(int moduleId, int paramIndex, float value);
    bool getModuleParameter(int moduleId, int paramIndex, float& value) const;
    bool setModuleParameter(int moduleId, const char* paramId, float value);
    bool getModuleParameter(int moduleId, const char* paramId, float& value) const;

    int addModuleByTypeId(const juce::String& typeId);
    bool removeModule(int moduleId);
    bool connectModules(const Connection& connection);
    bool disconnectModules(const Connection& connection);
    bool disconnectInput(int destModuleId, int destPortIndex);

private:
    void recompileGraph();
    void reclaimRetiredModules();

    ModularGraph modularGraph_;
    std::shared_ptr<CompiledGraph> compiledGraph_;
    std::vector<std::unique_ptr<Module>> pendingRetiredModules_;
    std::vector<std::unique_ptr<Module>> retiredModules_;
    std::vector<std::shared_ptr<CompiledGraph>> retiredGraphs_;
    double sampleRate_ = 44100.0;
    int blockSize_ = 512;
    bool isPrepared_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModularSynthProcessor)
};
