#pragma once

#include "PluginProcessor.h"
#include "UI/ModularCanvas.h"
#include "UI/ModuleBrowser.h"

//==============================================================================
class ModularSynthEditor final : public juce::AudioProcessorEditor,
                                 public juce::DragAndDropContainer
{
public:
    explicit ModularSynthEditor(ModularSynthProcessor&);
    ~ModularSynthEditor() override;

    //==============================================================================
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    ModularSynthProcessor& processorRef;
    ModuleBrowser browser_;
    ModularCanvas canvas_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModularSynthEditor)
};
