#pragma once

#include "PluginProcessor.h"

//==============================================================================
class ModularSynthEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ModularSynthEditor(ModularSynthProcessor&);
    ~ModularSynthEditor() override;

    //==============================================================================
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    ModularSynthProcessor& processorRef;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModularSynthEditor)
};
