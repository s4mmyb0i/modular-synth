#include "UI/MixerComponent.h"

#include "Engine/Module.h"

namespace
{
void configureLevelKnob(juce::Slider& knob, juce::LookAndFeel& lookAndFeel, const Param& param)
{
    knob.setLookAndFeel(&lookAndFeel);
    knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 14);
    knob.setNumDecimalPlacesToDisplay(2);
    knob.setRange(param.minValue, param.maxValue, 0.01);
    knob.setRotaryParameters(
        juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    knob.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff4fc3f7));
    knob.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff5c6778));
    knob.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha(0.9f));
    knob.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1b1f27));
    knob.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff5c6778));
}
} // namespace

juce::Font MixerComponent::KnobLookAndFeel::getLabelFont(juce::Label&)
{
    return juce::Font(juce::FontOptions(8.0f));
}

MixerComponent::MixerComponent(ModularSynthProcessor& processor, int moduleId, Module& module)
    : ModuleComponent(moduleId, module.getDisplayName(), module)
    , processor_(processor)
    , moduleId_(moduleId)
{
    const Param* params = module.params();

    levelKnobs_.reserve(static_cast<size_t>(Mixer::kNumChannelParams));

    for (int i = 0; i < Mixer::kNumChannelParams; ++i)
    {
        const Param& param = params[i];
        auto knob = std::make_unique<juce::Slider>();
        configureLevelKnob(*knob, knobLookAndFeel_, param);
        knob->setTooltip("Level " + juce::String(i + 1));

        float level = param.defaultValue;
        if (processor_.getModuleParameter(moduleId_, i, level))
            knob->setValue(level, juce::dontSendNotification);

        knob->onValueChange = [this, i]
        {
            processor_.setModuleParameter(
                moduleId_, i, static_cast<float>(levelKnobs_[static_cast<size_t>(i)]->getValue()));
        };

        addChildComponent(*knob);
        levelKnobs_.push_back(std::move(knob));
    }

    const Param& outParam = params[Mixer::kOutLevelParamIndex];
    configureLevelKnob(outLevelKnob_, knobLookAndFeel_, outParam);
    outLevelKnob_.setTooltip("Output level");

    float outLevel = outParam.defaultValue;
    if (processor_.getModuleParameter(moduleId_, Mixer::kOutLevelParamIndex, outLevel))
        outLevelKnob_.setValue(outLevel, juce::dontSendNotification);

    outLevelKnob_.onValueChange = [this]
    {
        processor_.setModuleParameter(
            moduleId_, Mixer::kOutLevelParamIndex, static_cast<float>(outLevelKnob_.getValue()));
    };
    addAndMakeVisible(outLevelKnob_);

    addInputButton_.setTooltip("Add input");
    addInputButton_.onClick = [this] { addInputChannel(); };
    addAndMakeVisible(addInputButton_);

    removeInputButton_.setTooltip("Remove input");
    removeInputButton_.onClick = [this] { removeInputChannel(); };
    addAndMakeVisible(removeInputButton_);

    syncVisibleChannels();
    const auto size = preferredSizeForChannels(visibleChannelCount());
    setMinimumModuleSize(size.x, size.y);
    setSize(size.x, size.y);
}

MixerComponent::~MixerComponent()
{
    for (auto& knob : levelKnobs_)
        knob->setLookAndFeel(nullptr);

    outLevelKnob_.setLookAndFeel(nullptr);
}

Mixer& MixerComponent::mixer()
{
    return static_cast<Mixer&>(*processor_.getModularGraph().findModule(moduleId_));
}

const Mixer& MixerComponent::mixer() const
{
    return static_cast<const Mixer&>(*processor_.getModularGraph().findModule(moduleId_));
}

int MixerComponent::visibleChannelCount() const
{
    return mixer().getVisibleInputCount();
}

int MixerComponent::connectedChannelCount() const
{
    int count = 0;

    for (const Connection& connection : processor_.getModularGraph().connections())
        if (connection.destModuleId == moduleId_)
            count = juce::jmax(count, connection.destPortIndex + 1);

    return juce::jmin(count, Mixer::kNumInputs);
}

void MixerComponent::syncVisibleChannels()
{
    mixer().setVisibleInputCount(juce::jmax(visibleChannelCount(), connectedChannelCount()));
    updateChannelVisibility();
}

void MixerComponent::applyPreferredSize(bool shrinking)
{
    const auto size = preferredSizeForChannels(visibleChannelCount());
    setMinimumModuleSize(size.x, size.y);

    if (shrinking)
        setSize(juce::jmin(getWidth(), size.x), juce::jmin(getHeight(), size.y));
    else
        setSize(juce::jmax(getWidth(), size.x), juce::jmax(getHeight(), size.y));

    resized();
}

void MixerComponent::addInputChannel()
{
    const int nextCount = visibleChannelCount() + 1;
    if (nextCount > Mixer::kNumInputs)
        return;

    mixer().setVisibleInputCount(nextCount);
    updateChannelVisibility();
    applyPreferredSize(false);
}

void MixerComponent::removeInputChannel()
{
    const int nextCount = visibleChannelCount() - 1;
    if (nextCount < juce::jmax(1, connectedChannelCount()))
        return;

    mixer().setVisibleInputCount(nextCount);
    updateChannelVisibility();
    applyPreferredSize(true);
}

void MixerComponent::updateChannelVisibility()
{
    const int visible = visibleChannelCount();
    setVisiblePortCounts(visible, Mixer::kNumOutputs);

    for (int i = 0; i < static_cast<int>(levelKnobs_.size()); ++i)
        levelKnobs_[static_cast<size_t>(i)]->setVisible(i < visible);

    addInputButton_.setVisible(visible < Mixer::kNumInputs);
    removeInputButton_.setVisible(visible > juce::jmax(1, connectedChannelCount()));
}

juce::Point<int> MixerComponent::preferredSizeForChannels(int channelCount) const
{
    const int columns = juce::jlimit(2, 4, channelCount);
    const int banks = (channelCount + columns - 1) / columns;
    const int width = 120 * columns + 40;
    const int height =
        headerHeight + 28 + banks * kChannelBandHeight + juce::roundToInt(kOutStripHeight);
    return { juce::jmax(280, width), height };
}

juce::Rectangle<float> MixerComponent::getChannelArea() const
{
    auto body = getBodyBounds().toFloat().reduced(8.0f, 10.0f);
    body.removeFromBottom(kOutStripHeight);
    return body;
}

juce::Rectangle<float> MixerComponent::getOutArea() const
{
    auto body = getBodyBounds().toFloat().reduced(8.0f, 10.0f);
    return body.removeFromBottom(kOutStripHeight);
}

juce::Rectangle<float> MixerComponent::getChannelCell(int channelIndex) const
{
    auto area = getChannelArea();
    const int visible = juce::jmax(1, visibleChannelCount());
    const int columns = juce::jlimit(1, 4, visible);
    const int banks = (visible + columns - 1) / columns;
    constexpr float bankGap = 12.0f;
    constexpr float columnGap = 6.0f;
    const float bankHeight =
        (area.getHeight() - bankGap * static_cast<float>(juce::jmax(banks - 1, 0))) /
        static_cast<float>(juce::jmax(banks, 1));
    const float cellWidth = (area.getWidth() - columnGap * static_cast<float>(columns - 1)) /
                            static_cast<float>(columns);

    const int column = channelIndex % columns;
    const int bank = channelIndex / columns;

    return { area.getX() + static_cast<float>(column) * (cellWidth + columnGap),
             area.getY() + static_cast<float>(bank) * (bankHeight + bankGap),
             cellWidth,
             bankHeight };
}

MixerComponent::ChannelLayout MixerComponent::getChannelLayout(int channelIndex) const
{
    const auto cell = getChannelCell(channelIndex).reduced(kCellPadding);
    const float jackSize = static_cast<float>(portRadius * 2);
    const float portBlockHeight = kLabelHeight + 2.0f + jackSize;

    const float usableHeight = cell.getHeight();
    const float reserved = portBlockHeight + kElementGap;
    const float knobBlockHeight = juce::jmax(42.0f, usableHeight - reserved);
    const float knobDiameter = juce::jmax(28.0f, knobBlockHeight - kTextBoxHeight);
    const float knobWidth = juce::jmin(cell.getWidth(), knobDiameter + 8.0f);

    const float usedWithoutGaps = portBlockHeight + knobDiameter + kTextBoxHeight;
    const float gap = juce::jmax(6.0f, usableHeight - usedWithoutGaps);

    const float centreX = cell.getCentreX();
    float y = cell.getY();

    ChannelLayout layout;
    layout.audioJack = { centreX - jackSize * 0.5f, y + kLabelHeight + 2.0f, jackSize, jackSize };
    y += portBlockHeight + gap;

    layout.knobBounds = { juce::roundToInt(centreX - knobWidth * 0.5f),
                          juce::roundToInt(y),
                          juce::roundToInt(knobWidth),
                          juce::roundToInt(knobDiameter + kTextBoxHeight) };
    return layout;
}

juce::Rectangle<float> MixerComponent::getOutJack() const
{
    // const auto area = getOutArea();
    const float jackSize = static_cast<float>(portRadius * 2);
    const auto knob = getOutKnobBounds().toFloat();
    const float jackTop = knob.getCentreY() - jackSize * 0.5f;
    return { knob.getRight() + 18.0f, jackTop, jackSize, jackSize };
}

juce::Rectangle<int> MixerComponent::getOutKnobBounds() const
{
    const auto area = getOutArea().reduced(8.0f, 6.0f);
    const int knobHeight = juce::roundToInt(area.getHeight());
    const int knobWidth = juce::jmax(88, knobHeight - 4);
    const int groupWidth = knobWidth + 18 + portRadius * 2;
    const int x = juce::roundToInt(area.getCentreX() - static_cast<float>(groupWidth) * 0.5f);
    return { x, juce::roundToInt(area.getY()), knobWidth, knobHeight };
}

juce::Rectangle<float> MixerComponent::getPortBounds(bool isInput, int portIndex) const
{
    if (isInput)
        return getChannelLayout(portIndex).audioJack;

    juce::ignoreUnused(portIndex);
    return getOutJack();
}

void MixerComponent::paintBody(juce::Graphics& g, juce::Rectangle<int> bodyBounds)
{
    juce::ignoreUnused(bodyBounds);

    const int visible = visibleChannelCount();
    const int columns = juce::jlimit(1, 4, visible);

    for (int channel = 0; channel < visible; ++channel)
    {
        const auto cell = getChannelCell(channel).reduced(1.0f);

        const bool alt = ((channel % columns) + (channel / columns)) % 2 != 0;
        g.setColour(alt ? juce::Colour(0xff323844) : juce::Colour(0xff2c313c));
        g.fillRoundedRectangle(cell, 6.0f);

        g.setColour(juce::Colour(0xff4a5363).withAlpha(0.9f));
        g.drawRoundedRectangle(cell, 6.0f, 1.0f);
    }

    const auto outArea = getOutArea().reduced(1.0f);
    g.setColour(juce::Colour(0xff2c313c));
    g.fillRoundedRectangle(outArea, 6.0f);
    g.setColour(juce::Colour(0xff4a5363).withAlpha(0.9f));
    g.drawRoundedRectangle(outArea, 6.0f, 1.0f);
}

void MixerComponent::paintPortLabel(juce::Graphics& g,
                                    juce::Rectangle<float> portBounds,
                                    const Port& port,
                                    bool isInput)
{
    g.setColour(colourForPortKind(port.kind));
    g.fillEllipse(portBounds);
    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.drawEllipse(portBounds, 1.0f);

    g.setColour(juce::Colours::white.withAlpha(0.85f));
    g.setFont(juce::FontOptions(8.0f));

    juce::String label;
    if (!isInput)
        label = "Audio Out";
    else
        label = juce::String(port.name) + " In";

    auto labelBounds = juce::Rectangle<float>(portBounds.getCentreX() - 36.0f,
                                              portBounds.getY() - kLabelHeight - 1.0f,
                                              72.0f,
                                              kLabelHeight);
    g.drawText(label, labelBounds.toNearestInt(), juce::Justification::centred, true);
}

void MixerComponent::layoutBody(juce::Rectangle<int> bodyBounds)
{
    juce::ignoreUnused(bodyBounds);

    const int visible = visibleChannelCount();
    for (int i = 0; i < static_cast<int>(levelKnobs_.size()); ++i)
    {
        auto& knob = *levelKnobs_[static_cast<size_t>(i)];
        if (i >= visible)
        {
            knob.setVisible(false);
            continue;
        }

        const auto bounds = getChannelLayout(i).knobBounds;
        knob.setVisible(true);
        knob.setTextBoxStyle(
            juce::Slider::TextBoxBelow, false, juce::jmin(52, bounds.getWidth()), 14);
        knob.setBounds(bounds);
    }

    const auto outKnobBounds = getOutKnobBounds();
    outLevelKnob_.setTextBoxStyle(
        juce::Slider::TextBoxBelow, false, juce::jmin(64, outKnobBounds.getWidth()), 16);
    outLevelKnob_.setBounds(outKnobBounds);
}

void MixerComponent::resized()
{
    ModuleComponent::resized();

    auto header = getHeaderBounds().reduced(6, 4);
    header.removeFromLeft(deleteButtonSize + 8);

    if (addInputButton_.isVisible())
        addInputButton_.setBounds(header.removeFromRight(kAddButtonSize)
                                      .withSizeKeepingCentre(kAddButtonSize, kAddButtonSize));

    if (removeInputButton_.isVisible())
    {
        if (addInputButton_.isVisible())
            header.removeFromRight(4);
        removeInputButton_.setBounds(header.removeFromRight(kAddButtonSize)
                                         .withSizeKeepingCentre(kAddButtonSize, kAddButtonSize));
    }
}
