#pragma once

#include "Plugin/PluginProcessor.h"
#include "UI/ModuleComponent.h"

class OscillatorComponent final : public ModuleComponent
{
public:
    OscillatorComponent(ModularSynthProcessor& processor, int moduleId, Module& module);

protected:
    void layoutBody(juce::Rectangle<int> bodyBounds) override;

private:
    ModularSynthProcessor& processor_;
    int moduleId_ = -1;
    juce::Slider frequencySlider_;
    juce::Label frequencyLabel_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OscillatorComponent)
};
