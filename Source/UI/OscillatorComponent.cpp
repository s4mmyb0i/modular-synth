#include "UI/OscillatorComponent.h"

#include "Engine/Module.h"

namespace
{
constexpr const char* kFrequencyParamId = "frequencyHz";
}

juce::Font OscillatorComponent::KnobLookAndFeel::getLabelFont(juce::Label&)
{
    return juce::Font(juce::FontOptions(8.0f));
}

OscillatorComponent::OscillatorComponent(ModularSynthProcessor& processor,
                                         int moduleId,
                                         Module& module)
    : ModuleComponent(moduleId, module.getDisplayName(), module)
    , processor_(processor)
    , moduleId_(moduleId)
{
    const int paramIndex = module.findParamIndex(kFrequencyParamId);
    const Param* param = paramIndex >= 0 ? &module.params()[paramIndex] : nullptr;

    frequencySlider_.setLookAndFeel(&knobLookAndFeel_);
    frequencySlider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    frequencySlider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 14);
    frequencySlider_.setNumDecimalPlacesToDisplay(1);
    frequencySlider_.setRange(param != nullptr ? param->minValue : 20.0,
                              param != nullptr ? param->maxValue : 20000.0,
                              0.1);
    frequencySlider_.setSkewFactorFromMidPoint(440.0);
    frequencySlider_.setTextValueSuffix(" Hz");
    frequencySlider_.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                                         juce::MathConstants<float>::pi * 2.8f,
                                         true);
    frequencySlider_.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff4fc3f7));
    frequencySlider_.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff5c6778));
    frequencySlider_.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha(0.9f));
    frequencySlider_.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1b1f27));
    frequencySlider_.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff5c6778));
    frequencySlider_.setTooltip("Frequency");

    float frequencyHz = param != nullptr ? param->defaultValue : 220.0f;
    if (processor_.getModuleParameter(moduleId_, kFrequencyParamId, frequencyHz))
        frequencySlider_.setValue(frequencyHz, juce::dontSendNotification);

    frequencySlider_.onValueChange = [this]
    {
        processor_.setModuleParameter(
            moduleId_, kFrequencyParamId, static_cast<float>(frequencySlider_.getValue()));
    };

    addAndMakeVisible(frequencySlider_);
    updateFrequencyControl();
    setMinimumModuleSize(kModuleWidth, kModuleHeight);
    setSize(kModuleWidth, kModuleHeight);
}

bool OscillatorComponent::isPitchPatched() const
{
    for (const Connection& connection : processor_.getModularGraph().connections())
        if (connection.destModuleId == moduleId_ && connection.destPortIndex == kPitchInputIndex)
            return true;

    return false;
}

void OscillatorComponent::updateFrequencyControl()
{
    const bool pitchPatched = isPitchPatched();
    frequencySlider_.setEnabled(!pitchPatched);
    frequencySlider_.setAlpha(pitchPatched ? 0.4f : 1.0f);
    frequencySlider_.setTooltip(pitchPatched ? "Pitch driven by CV" : "Frequency");
}

OscillatorComponent::~OscillatorComponent()
{
    frequencySlider_.setLookAndFeel(nullptr);
}

OscillatorComponent::Layout OscillatorComponent::getLayout() const
{
    Layout layout;
    layout.panel = getBodyBounds().toFloat().reduced(6.0f, 8.0f);

    const auto content = layout.panel.reduced(kPanelPadding);
    const float jackSize = static_cast<float>(portRadius * 2);
    const float portBlockHeight = kLabelHeight + 2.0f + jackSize;
    constexpr int numPortBlocks = 3; // Pitch, FM, Out
    constexpr int numGaps = 3;

    const float usableHeight = content.getHeight();
    const float reserved =
        static_cast<float>(numPortBlocks) * portBlockHeight + static_cast<float>(numGaps) * kElementGap;
    const float knobBlockHeight = juce::jmax(72.0f, usableHeight - reserved);
    const float knobDiameter = juce::jmax(56.0f, knobBlockHeight - kTextBoxHeight);
    const float knobWidth = juce::jmin(content.getWidth(), knobDiameter + 12.0f);

    const float usedWithoutGaps =
        static_cast<float>(numPortBlocks) * portBlockHeight + knobDiameter + kTextBoxHeight;
    const float gap = juce::jmax(6.0f, (usableHeight - usedWithoutGaps) / static_cast<float>(numGaps));

    const float centreX = content.getCentreX();
    float y = content.getY();

    auto makeJack = [centreX, jackSize](float topY) -> juce::Rectangle<float>
    {
        const float jackTop = topY + kLabelHeight + 2.0f;
        return { centreX - jackSize * 0.5f, jackTop, jackSize, jackSize };
    };

    layout.pitchJack = makeJack(y);
    y += portBlockHeight + gap;

    layout.fmJack = makeJack(y);
    y += portBlockHeight + gap;

    layout.knobBounds = { juce::roundToInt(centreX - knobWidth * 0.5f),
                          juce::roundToInt(y),
                          juce::roundToInt(knobWidth),
                          juce::roundToInt(knobDiameter + kTextBoxHeight) };
    y += knobDiameter + kTextBoxHeight + gap;

    layout.outJack = makeJack(y);
    return layout;
}

juce::Rectangle<float> OscillatorComponent::getPortBounds(bool isInput, int portIndex) const
{
    const auto layout = getLayout();

    if (isInput)
        return portIndex == 0 ? layout.pitchJack : layout.fmJack;

    return layout.outJack;
}

void OscillatorComponent::paintBody(juce::Graphics& g, juce::Rectangle<int> bodyBounds)
{
    juce::ignoreUnused(bodyBounds);

    const auto panel = getLayout().panel;
    g.setColour(juce::Colour(0xff2c313c));
    g.fillRoundedRectangle(panel, 6.0f);
    g.setColour(juce::Colour(0xff4a5363).withAlpha(0.9f));
    g.drawRoundedRectangle(panel, 6.0f, 1.0f);
}

void OscillatorComponent::paintPortLabel(juce::Graphics& g,
                                         juce::Rectangle<float> portBounds,
                                         const Port& port,
                                         bool isInput)
{
    juce::ignoreUnused(isInput);

    g.setColour(colourForPortKind(port.kind));
    g.fillEllipse(portBounds);
    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.drawEllipse(portBounds, 1.0f);

    g.setColour(juce::Colours::white.withAlpha(0.85f));
    g.setFont(juce::FontOptions(8.0f));

    juce::String label = port.name;
    if (label == "Pitch")
        label = isPitchPatched() ? "Pitch CV" : "Pitch In";
    else if (label == "FM")
        label = "FM In";
    else if (label == "Out")
        label = "Audio Out";

    auto labelBounds = juce::Rectangle<float>(portBounds.getCentreX() - 36.0f,
                                              portBounds.getY() - kLabelHeight - 1.0f,
                                              72.0f,
                                              kLabelHeight);
    g.drawText(label, labelBounds.toNearestInt(), juce::Justification::centred, true);
}

void OscillatorComponent::layoutBody(juce::Rectangle<int> bodyBounds)
{
    juce::ignoreUnused(bodyBounds);

    const auto bounds = getLayout().knobBounds;
    frequencySlider_.setTextBoxStyle(
        juce::Slider::TextBoxBelow, false, juce::jmin(64, bounds.getWidth()), 14);
    frequencySlider_.setBounds(bounds);
}
