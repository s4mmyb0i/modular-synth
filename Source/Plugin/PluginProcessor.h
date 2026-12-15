#pragma once

#include "Engine/CompiledGraph.h"
#include "Engine/ModularGraph.h"
#include "Engine/Module.h"

#include <juce_audio_processors/juce_audio_processors.h>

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

    bool setModuleParameter(int moduleId, ParamId paramId, float value);
    bool getModuleParameter(int moduleId, ParamId paramId, float& value) const;

private:
    //==============================================================================
    ModularGraph modularGraph_;
    CompiledGraph compiledGraph_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModularSynthProcessor)
};
