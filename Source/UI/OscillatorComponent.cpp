#include "UI/OscillatorComponent.h"

#include "Engine/Module.h"

OscillatorComponent::OscillatorComponent(ModularSynthProcessor& processor,
                                         int moduleId,
                                         Module& module)
    : ModuleComponent(moduleId, module.getDisplayName(), module)
    , processor_(processor)
    , moduleId_(moduleId)
{
    frequencyLabel_.setText("Freq", juce::dontSendNotification);
    frequencyLabel_.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(frequencyLabel_);

    frequencySlider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    frequencySlider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
    frequencySlider_.setRange(20.0, 2000.0, 0.1);
    frequencySlider_.setSkewFactorFromMidPoint(440.0);
    frequencySlider_.setTextValueSuffix(" Hz");

    float frequencyHz = 220.0f;
    if (processor_.getModuleParameter(moduleId_, ParamId::frequencyHz, frequencyHz))
        frequencySlider_.setValue(frequencyHz, juce::dontSendNotification);

    frequencySlider_.onValueChange = [this]
    {
        processor_.setModuleParameter(
            moduleId_, ParamId::frequencyHz, static_cast<float>(frequencySlider_.getValue()));
    };

    addAndMakeVisible(frequencySlider_);
    setSize(200, 210);
}

void OscillatorComponent::layoutBody(juce::Rectangle<int> bodyBounds)
{
    auto area = bodyBounds.reduced(8);
    frequencyLabel_.setBounds(area.removeFromTop(18));
    frequencySlider_.setBounds(area.removeFromTop(110));
}
