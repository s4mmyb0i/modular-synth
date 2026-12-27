#include "UI/OutputComponent.h"

#include "Engine/Module.h"

juce::Font OutputComponent::KnobLookAndFeel::getLabelFont(juce::Label&)
{
    return juce::Font(juce::FontOptions(8.0f));
}

OutputComponent::OutputComponent(ModularSynthProcessor& processor, int moduleId, Module& module)
    : ModuleComponent(moduleId, module.getDisplayName(), module)
    , processor_(processor)
    , moduleId_(moduleId)
{
    const int numParams = module.numParams();
    const Param* params = module.params();

    amountKnobs_.reserve(static_cast<size_t>(numParams));

    for (int i = 0; i < numParams; ++i)
    {
        const Param& param = params[i];

        auto knob = std::make_unique<juce::Slider>();
        knob->setLookAndFeel(&knobLookAndFeel_);
        knob->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        knob->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 14);
        knob->setNumDecimalPlacesToDisplay(2);
        knob->setRange(param.minValue, param.maxValue, 0.01);
        knob->setRotaryParameters(
            juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        knob->setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffffb74d));
        knob->setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff5c6778));
        knob->setColour(juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha(0.9f));
        knob->setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1b1f27));
        knob->setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff5c6778));
        knob->setTooltip("Amount " + juce::String(i + 1));

        float amount = param.defaultValue;
        if (processor_.getModuleParameter(moduleId_, i, amount))
            knob->setValue(amount, juce::dontSendNotification);

        knob->onValueChange = [this, i]
        {
            processor_.setModuleParameter(
                moduleId_, i, static_cast<float>(amountKnobs_[static_cast<size_t>(i)]->getValue()));
        };

        addChildComponent(*knob);
        amountKnobs_.push_back(std::move(knob));
    }

    addChannelButton_.setTooltip("Add channel");
    addChannelButton_.onClick = [this] { addChannel(); };
    addAndMakeVisible(addChannelButton_);

    removeChannelButton_.setTooltip("Remove channel");
    removeChannelButton_.onClick = [this] { removeChannel(); };
    addAndMakeVisible(removeChannelButton_);

    syncVisibleChannels();
    const auto size = preferredSizeForChannels(visibleChannelCount());
    setMinimumModuleSize(size.x, size.y);
    setSize(size.x, size.y);
}

OutputComponent::~OutputComponent()
{
    for (auto& knob : amountKnobs_)
        knob->setLookAndFeel(nullptr);
}

Output& OutputComponent::output()
{
    return static_cast<Output&>(*processor_.getModularGraph().findModule(moduleId_));
}

const Output& OutputComponent::output() const
{
    return static_cast<const Output&>(*processor_.getModularGraph().findModule(moduleId_));
}

int OutputComponent::visibleChannelCount() const
{
    return output().getVisibleChannelCount();
}

int OutputComponent::channelForInputPort(int portIndex) const
{
    return portIndex < Output::kNumChannels ? portIndex : portIndex - Output::kNumChannels;
}

int OutputComponent::connectedChannelCount() const
{
    int count = 0;

    for (const Connection& connection : processor_.getModularGraph().connections())
    {
        if (connection.destModuleId == moduleId_)
            count = juce::jmax(count, channelForInputPort(connection.destPortIndex) + 1);

        if (connection.sourceModuleId == moduleId_)
            count = juce::jmax(count, connection.sourcePortIndex + 1);
    }

    return juce::jmin(count, Output::kNumChannels);
}

void OutputComponent::syncVisibleChannels()
{
    output().setVisibleChannelCount(juce::jmax(visibleChannelCount(), connectedChannelCount()));
    updateChannelVisibility();
}

void OutputComponent::applyPreferredSize(bool shrinking)
{
    const auto size = preferredSizeForChannels(visibleChannelCount());
    setMinimumModuleSize(size.x, size.y);

    if (shrinking)
        setSize(juce::jmin(getWidth(), size.x), juce::jmin(getHeight(), size.y));
    else
        setSize(juce::jmax(getWidth(), size.x), juce::jmax(getHeight(), size.y));

    resized();
}

void OutputComponent::addChannel()
{
    const int nextCount = visibleChannelCount() + 1;
    if (nextCount > Output::kNumChannels)
        return;

    output().setVisibleChannelCount(nextCount);
    updateChannelVisibility();
    applyPreferredSize(false);
}

void OutputComponent::removeChannel()
{
    const int nextCount = visibleChannelCount() - 1;
    if (nextCount < juce::jmax(1, connectedChannelCount()))
        return;

    output().setVisibleChannelCount(nextCount);
    updateChannelVisibility();
    applyPreferredSize(true);
}

void OutputComponent::updateChannelVisibility()
{
    const int visible = visibleChannelCount();

    for (int i = 0; i < static_cast<int>(amountKnobs_.size()); ++i)
        amountKnobs_[static_cast<size_t>(i)]->setVisible(i < visible);

    addChannelButton_.setVisible(visible < Output::kNumChannels);
    removeChannelButton_.setVisible(visible > juce::jmax(1, connectedChannelCount()));
}

juce::Point<int> OutputComponent::preferredSizeForChannels(int channelCount) const
{
    const int columns = juce::jlimit(2, 4, channelCount);
    const int banks = (channelCount + columns - 1) / columns;
    const int width = 120 * columns + 40;
    const int height = headerHeight + 28 + banks * kChannelBandHeight;
    return { juce::jmax(280, width), height };
}

bool OutputComponent::isInputPortShown(int portIndex) const
{
    return channelForInputPort(portIndex) < visibleChannelCount();
}

bool OutputComponent::isOutputPortShown(int portIndex) const
{
    return portIndex >= 0 && portIndex < visibleChannelCount();
}

juce::Rectangle<float> OutputComponent::getChannelArea() const
{
    return getBodyBounds().toFloat().reduced(8.0f, 10.0f);
}

juce::Rectangle<float> OutputComponent::getChannelCell(int channelIndex) const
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

OutputComponent::ChannelLayout OutputComponent::getChannelLayout(int channelIndex) const
{
    const auto cell = getChannelCell(channelIndex).reduced(kCellPadding);
    const float jackSize = static_cast<float>(portRadius * 2);

    const float portBlockHeight = kLabelHeight + 2.0f + jackSize;
    constexpr int numPortBlocks = 3; // Audio, Amount, Out
    constexpr int numGaps = 3;

    const float usableHeight = cell.getHeight();
    const float reserved = static_cast<float>(numPortBlocks) * portBlockHeight +
                           static_cast<float>(numGaps) * kElementGap;
    const float knobBlockHeight = juce::jmax(42.0f, usableHeight - reserved);
    const float knobDiameter = juce::jmax(28.0f, knobBlockHeight - kTextBoxHeight);
    const float knobWidth = juce::jmin(cell.getWidth(), knobDiameter + 8.0f);

    const float usedWithoutGaps =
        static_cast<float>(numPortBlocks) * portBlockHeight + knobDiameter + kTextBoxHeight;
    const float gap =
        juce::jmax(6.0f, (usableHeight - usedWithoutGaps) / static_cast<float>(numGaps));

    const float centreX = cell.getCentreX();
    float y = cell.getY();

    auto makeJack = [centreX, jackSize](float topY) -> juce::Rectangle<float>
    {
        const float jackTop = topY + kLabelHeight + 2.0f;
        return { centreX - jackSize * 0.5f, jackTop, jackSize, jackSize };
    };

    ChannelLayout layout;
    layout.audioJack = makeJack(y);
    y += portBlockHeight + gap;

    layout.amountJack = makeJack(y);
    y += portBlockHeight + gap;

    layout.knobBounds = { juce::roundToInt(centreX - knobWidth * 0.5f),
                          juce::roundToInt(y),
                          juce::roundToInt(knobWidth),
                          juce::roundToInt(knobDiameter + kTextBoxHeight) };
    y += knobDiameter + kTextBoxHeight + gap;

    layout.outJack = makeJack(y);
    return layout;
}

juce::Rectangle<float> OutputComponent::getPortBounds(bool isInput, int portIndex) const
{
    if (isInput)
    {
        const auto layout = getChannelLayout(channelForInputPort(portIndex));
        return portIndex >= Output::kNumChannels ? layout.amountJack : layout.audioJack;
    }

    return getChannelLayout(portIndex).outJack;
}

void OutputComponent::paintBody(juce::Graphics& g, juce::Rectangle<int> bodyBounds)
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
}

void OutputComponent::paintPortLabel(juce::Graphics& g,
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

    const juce::String channelNumber = juce::String(port.name).retainCharacters("0123456789");
    juce::String label;
    if (!isInput)
        label = "Out " + channelNumber;
    else if (port.kind == PortKind::audio)
        label = "Audio " + channelNumber + " In";
    else
        label = "Amount " + channelNumber + " In";

    auto labelBounds = juce::Rectangle<float>(portBounds.getCentreX() - 36.0f,
                                              portBounds.getY() - kLabelHeight - 1.0f,
                                              72.0f,
                                              kLabelHeight);
    g.drawText(label, labelBounds.toNearestInt(), juce::Justification::centred, true);
}

void OutputComponent::layoutBody(juce::Rectangle<int> bodyBounds)
{
    juce::ignoreUnused(bodyBounds);

    const int visible = visibleChannelCount();
    const int numParams = static_cast<int>(amountKnobs_.size());
    for (int i = 0; i < numParams; ++i)
    {
        auto& knob = *amountKnobs_[static_cast<size_t>(i)];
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
}

void OutputComponent::resized()
{
    ModuleComponent::resized();

    auto header = getHeaderBounds().reduced(6, 4);

    if (addChannelButton_.isVisible())
        addChannelButton_.setBounds(header.removeFromRight(kAddButtonSize)
                                        .withSizeKeepingCentre(kAddButtonSize, kAddButtonSize));

    if (removeChannelButton_.isVisible())
    {
        if (addChannelButton_.isVisible())
            header.removeFromRight(4);
        removeChannelButton_.setBounds(header.removeFromRight(kAddButtonSize)
                                           .withSizeKeepingCentre(kAddButtonSize, kAddButtonSize));
    }
}
