#include "UI/ModuleComponent.h"

ModuleComponent::ModuleComponent(int moduleId,
                                 juce::String title,
                                 const Module& module,
                                 int visibleInputCount,
                                 int visibleOutputCount)
    : moduleId_(moduleId)
    , title_(std::move(title))
    , visibleInputs_(visibleInputCount < 0 ? module.numInputs()
                                           : juce::jmin(visibleInputCount, module.numInputs()))
    , visibleOutputs_(visibleOutputCount < 0 ? module.numOutputs()
                                             : juce::jmin(visibleOutputCount, module.numOutputs()))
    , inputs_(module.inputs())
    , outputs_(module.outputs())
{
    constrainer_.setMinimumOnscreenAmounts(headerHeight, 40, 40, 40);
    setSize(190, preferredHeight());
}

int ModuleComponent::preferredHeight() const
{
    const int portRows = juce::jmax(visibleInputs_, visibleOutputs_, 1);
    return headerHeight + portMargin * 2 + portRows * portSpacing;
}

juce::Rectangle<int> ModuleComponent::getBodyBounds() const
{
    return getLocalBounds().reduced(1).withTrimmedTop(headerHeight);
}

juce::Colour ModuleComponent::colourForPortKind(PortKind kind)
{
    switch (kind)
    {
        case PortKind::audio:
            return juce::Colour(0xff4fc3f7);
        case PortKind::modulation:
            return juce::Colour(0xffffb74d);
        case PortKind::trigger:
            return juce::Colour(0xff81c784);
    }

    return juce::Colours::white;
}

juce::Rectangle<float> ModuleComponent::getPortBounds(bool isInput, int portIndex) const
{
    const float y = static_cast<float>(headerHeight + portMargin + portIndex * portSpacing);
    const float x = isInput ? 0.0f : static_cast<float>(getWidth() - portRadius * 2);
    return { x,
             y - static_cast<float>(portRadius),
             static_cast<float>(portRadius * 2),
             static_cast<float>(portRadius * 2) };
}

juce::Point<float> ModuleComponent::getPortCentreInParent(bool isInput, int portIndex) const
{
    return getPortBounds(isInput, portIndex).getCentre() + getBounds().toFloat().getTopLeft();
}

void ModuleComponent::paintBody(juce::Graphics& g, juce::Rectangle<int> bodyBounds)
{
    juce::ignoreUnused(g, bodyBounds);
}

void ModuleComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(0.5f);

    g.setColour(juce::Colour(0xff2a2f38));
    g.fillRoundedRectangle(bounds, 8.0f);

    g.setColour(juce::Colour(0xff3d4654));
    g.fillRoundedRectangle(bounds.removeFromTop(static_cast<float>(headerHeight)), 8.0f);

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.drawText(title_,
               getLocalBounds().removeFromTop(headerHeight).reduced(10, 0),
               juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff5c6778));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 8.0f, 1.0f);

    auto drawPortLabel = [&g](juce::Rectangle<float> portBounds, const Port& port, bool isInput)
    {
        g.setColour(colourForPortKind(port.kind));
        g.fillEllipse(portBounds);
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.drawEllipse(portBounds, 1.0f);

        g.setColour(juce::Colours::white.withAlpha(0.75f));
        g.setFont(juce::FontOptions(11.0f));

        auto labelBounds = portBounds.withWidth(70.0f);
        if (isInput)
            labelBounds = labelBounds.translated(14.0f, -2.0f);
        else
            labelBounds = labelBounds.translated(-78.0f, -2.0f);

        g.drawText(port.name,
                   labelBounds.toNearestInt(),
                   isInput ? juce::Justification::centredLeft : juce::Justification::centredRight);
    };

    for (int i = 0; i < visibleInputs_; ++i)
        drawPortLabel(getPortBounds(true, i), inputs_[i], true);

    for (int i = 0; i < visibleOutputs_; ++i)
        drawPortLabel(getPortBounds(false, i), outputs_[i], false);

    paintBody(g, getBodyBounds());
}

void ModuleComponent::resized()
{
    layoutBody(getBodyBounds().reduced(14, 10));
}

void ModuleComponent::mouseDown(const juce::MouseEvent& event)
{
    dragger_.startDraggingComponent(this, event);
}

void ModuleComponent::mouseDrag(const juce::MouseEvent& event)
{
    dragger_.dragComponent(this, event, &constrainer_);

    if (auto* parent = getParentComponent())
        parent->repaint();
}
