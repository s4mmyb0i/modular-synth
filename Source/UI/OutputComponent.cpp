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
        knob->setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                                  juce::MathConstants<float>::pi * 2.8f,
                                  true);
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
                moduleId_,
                i,
                static_cast<float>(amountKnobs_[static_cast<size_t>(i)]->getValue()));
        };

        addAndMakeVisible(*knob);
        amountKnobs_.push_back(std::move(knob));
    }

    setMinimumModuleSize(kModuleWidth, kModuleHeight);
    setSize(kModuleWidth, kModuleHeight);
}

OutputComponent::~OutputComponent()
{
    for (auto& knob : amountKnobs_)
        knob->setLookAndFeel(nullptr);
}

juce::Rectangle<float> OutputComponent::getChannelCell(int channelIndex) const
{
    auto body = getBodyBounds().toFloat().reduced(8.0f, 10.0f);
    constexpr float bankGap = 12.0f;
    constexpr float columnGap = 6.0f;
    const float bankHeight = (body.getHeight() - bankGap) * 0.5f;
    const float cellWidth =
        (body.getWidth() - columnGap * static_cast<float>(kColumns - 1)) / static_cast<float>(kColumns);

    const int column = channelIndex % kColumns;
    const int bank = channelIndex / kColumns;

    return { body.getX() + static_cast<float>(column) * (cellWidth + columnGap),
             body.getY() + static_cast<float>(bank) * (bankHeight + bankGap),
             cellWidth,
             bankHeight };
}

OutputComponent::ChannelLayout OutputComponent::getChannelLayout(int channelIndex) const
{
    const auto cell = getChannelCell(channelIndex).reduced(kCellPadding);
    const float jackSize = static_cast<float>(portRadius * 2);

    // One port row = label above jack.
    const float portBlockHeight = kLabelHeight + 2.0f + jackSize;
    constexpr int numPortBlocks = 3; // Audio, Amount, Out
    constexpr int numGaps = 3;       // between the four stacked elements

    const float usableHeight = cell.getHeight();
    const float reserved =
        static_cast<float>(numPortBlocks) * portBlockHeight + static_cast<float>(numGaps) * kElementGap;
    const float knobBlockHeight = juce::jmax(42.0f, usableHeight - reserved);
    const float knobDiameter = juce::jmax(28.0f, knobBlockHeight - kTextBoxHeight);
    const float knobWidth = juce::jmin(cell.getWidth(), knobDiameter + 8.0f);

    // Recompute a uniform gap so everything fits exactly in the cell.
    const float usedWithoutGaps =
        static_cast<float>(numPortBlocks) * portBlockHeight + knobDiameter + kTextBoxHeight;
    const float gap = juce::jmax(6.0f, (usableHeight - usedWithoutGaps) / static_cast<float>(numGaps));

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

    const int knobX = juce::roundToInt(centreX - knobWidth * 0.5f);
    const int knobY = juce::roundToInt(y);
    layout.knobBounds = { knobX, knobY, juce::roundToInt(knobWidth),
                          juce::roundToInt(knobDiameter + kTextBoxHeight) };
    y += knobDiameter + kTextBoxHeight + gap;

    layout.outJack = makeJack(y);
    return layout;
}

juce::Rectangle<float> OutputComponent::getPortBounds(bool isInput, int portIndex) const
{
    if (isInput)
    {
        const int channel = portIndex < Output::kNumChannels ? portIndex
                                                             : portIndex - Output::kNumChannels;
        const auto layout = getChannelLayout(channel);
        return portIndex >= Output::kNumChannels ? layout.amountJack : layout.audioJack;
    }

    return getChannelLayout(portIndex).outJack;
}

void OutputComponent::paintBody(juce::Graphics& g, juce::Rectangle<int> bodyBounds)
{
    juce::ignoreUnused(bodyBounds);

    for (int channel = 0; channel < Output::kNumChannels; ++channel)
    {
        const auto cell = getChannelCell(channel).reduced(1.0f);

        const bool alt = ((channel % kColumns) + (channel / kColumns)) % 2 != 0;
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

    const int numParams = static_cast<int>(amountKnobs_.size());
    for (int i = 0; i < numParams; ++i)
    {
        const auto bounds = getChannelLayout(i).knobBounds;
        auto& knob = *amountKnobs_[static_cast<size_t>(i)];
        knob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, juce::jmin(52, bounds.getWidth()), 14);
        knob.setBounds(bounds);
    }
}
