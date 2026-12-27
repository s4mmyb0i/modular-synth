#include "UI/ModuleComponent.h"

ModuleComponent::DeleteButton::DeleteButton()
    : juce::Button("delete")
{
    setTooltip("Delete module");
}

void ModuleComponent::DeleteButton::paintButton(juce::Graphics& g,
                                                bool isMouseOverButton,
                                                bool isButtonDown)
{
    auto bounds = getLocalBounds().toFloat().reduced(1.0f);
    const float alpha = isButtonDown ? 1.0f : (isMouseOverButton ? 0.9f : 0.7f);

    g.setColour(juce::Colour(0xff3d4654).withAlpha(isMouseOverButton ? 1.0f : 0.85f));
    g.fillRoundedRectangle(bounds, 3.0f);

    g.setColour(juce::Colours::white.withAlpha(alpha));
    auto cross = bounds.reduced(4.5f);
    g.drawLine(cross.getX(), cross.getY(), cross.getRight(), cross.getBottom(), 1.8f);
    g.drawLine(cross.getRight(), cross.getY(), cross.getX(), cross.getBottom(), 1.8f);
}

ModuleComponent::ModuleComponent(int moduleId,
                                 juce::String title,
                                 const Module& module,
                                 int visibleInputCount,
                                 int visibleOutputCount)
    : visibleInputs_(visibleInputCount < 0 ? module.numInputs()
                                           : juce::jmin(visibleInputCount, module.numInputs()))
    , visibleOutputs_(visibleOutputCount < 0 ? module.numOutputs()
                                             : juce::jmin(visibleOutputCount, module.numOutputs()))
    , inputPortCount_(module.numInputs())
    , outputPortCount_(module.numOutputs())
    , inputs_(module.inputs())
    , outputs_(module.outputs())
    , moduleId_(moduleId)
    , title_(std::move(title))
    , resizer_(this, &constrainer_)
    , canDelete_(module.hostOutputChannelCount() <= 0)
{
    const int minHeight = getPreferredHeight();
    constrainer_.setMinimumOnscreenAmounts(headerHeight, 40, 40, 40);
    constrainer_.setSizeLimits(180, minHeight, 560, 1400);
    setSize(220, minHeight);

    deleteButton_.onClick = [this]
    {
        if (canDelete_ && onDeleteRequested_)
            onDeleteRequested_(moduleId_);
    };
    addChildComponent(deleteButton_);
    deleteButton_.setVisible(canDelete_);

    addAndMakeVisible(resizer_);
    resizer_.setAlwaysOnTop(true);
}

void ModuleComponent::setCableDragCallbacks(
    std::function<void(int moduleId, PortHit port)> onDragStarted,
    std::function<void(juce::Point<float> canvasPoint)> onDragMoved,
    std::function<void(juce::Point<float> canvasPoint)> onDragEnded)
{
    onCableDragStarted_ = std::move(onDragStarted);
    onCableDragMoved_ = std::move(onDragMoved);
    onCableDragEnded_ = std::move(onDragEnded);
}

void ModuleComponent::setOnInputDisconnectRequested(
    std::function<void(int moduleId, int portIndex)> callback)
{
    onInputDisconnectRequested_ = std::move(callback);
}

void ModuleComponent::setOnDeleteRequested(std::function<void(int moduleId)> callback)
{
    onDeleteRequested_ = std::move(callback);
}

void ModuleComponent::setOnBroughtToFront(std::function<void(int moduleId)> callback)
{
    onBroughtToFront_ = std::move(callback);
}

void ModuleComponent::setMinimumModuleSize(int width, int height)
{
    constrainer_.setSizeLimits(width, height, juce::jmax(width, 720), juce::jmax(height, 1400));
}

void ModuleComponent::setVisiblePortCounts(int inputCount, int outputCount)
{
    visibleInputs_ = juce::jlimit(0, inputPortCount_, inputCount);
    visibleOutputs_ = juce::jlimit(0, outputPortCount_, outputCount);
}

bool ModuleComponent::isInputPortShown(int portIndex) const
{
    return portIndex >= 0 && portIndex < visibleInputs_;
}

bool ModuleComponent::isOutputPortShown(int portIndex) const
{
    return portIndex >= 0 && portIndex < visibleOutputs_;
}

int ModuleComponent::getPortRowCount() const
{
    return juce::jmax(visibleInputs_, visibleOutputs_, 1);
}

int ModuleComponent::getPreferredHeight() const
{
    const int rows = getPortRowCount();
    return headerHeight + portMargin * 2 + juce::jmax(rows - 1, 0) * minPortSpacing +
           portRadius * 2;
}

juce::Rectangle<int> ModuleComponent::getHeaderBounds() const
{
    return getLocalBounds().reduced(1).removeFromTop(headerHeight);
}

juce::Rectangle<int> ModuleComponent::getBodyBounds() const
{
    return getLocalBounds().reduced(1).withTrimmedTop(headerHeight);
}

juce::Rectangle<int> ModuleComponent::getContentBounds() const
{
    return getBodyBounds()
        .withTrimmedLeft(getLeftContentInset())
        .withTrimmedRight(getRightContentInset())
        .reduced(4, 8);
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

float ModuleComponent::getChannelCentreY(int channelIndex, int channelCount) const
{
    const auto body = getBodyBounds().toFloat();
    const float top = body.getY() + static_cast<float>(portMargin);
    const float bottom = body.getBottom() - static_cast<float>(portMargin);

    if (channelCount <= 1)
        return 0.5f * (top + bottom);

    const float t = static_cast<float>(channelIndex) / static_cast<float>(channelCount - 1);
    return top + t * (bottom - top);
}

juce::Rectangle<float> ModuleComponent::getPortBounds(bool isInput, int portIndex) const
{
    const int count = isInput ? visibleInputs_ : visibleOutputs_;
    const float y = getChannelCentreY(portIndex, count);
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

PortKind ModuleComponent::getPortKind(bool isInput, int portIndex) const
{
    if (isInput)
        return inputs_[portIndex].kind;

    return outputs_[portIndex].kind;
}

std::optional<PortHit> ModuleComponent::hitTestPort(juce::Point<float> localPoint) const
{
    auto testSide = [this, localPoint](bool isInput, int count) -> std::optional<PortHit>
    {
        for (int i = 0; i < count; ++i)
        {
            const bool shown = isInput ? isInputPortShown(i) : isOutputPortShown(i);
            if (!shown)
                continue;

            auto bounds = getPortBounds(isInput, i).expanded(static_cast<float>(portHitPadding));
            if (bounds.contains(localPoint))
                return PortHit{ isInput, i, getPortKind(isInput, i) };
        }

        return std::nullopt;
    };

    if (auto hit = testSide(true, inputPortCount_))
        return hit;

    return testSide(false, outputPortCount_);
}

juce::Point<float> ModuleComponent::toCanvasPoint(juce::Point<float> localPoint) const
{
    return localPoint + getBounds().toFloat().getTopLeft();
}

void ModuleComponent::notifyParentRepaint()
{
    if (auto* parent = getParentComponent())
        parent->repaint();
}

void ModuleComponent::bringModuleToFront()
{
    toFront(false);
    if (onBroughtToFront_)
        onBroughtToFront_(moduleId_);
    notifyParentRepaint();
}

void ModuleComponent::paintBody(juce::Graphics& g, juce::Rectangle<int> bodyBounds)
{
    juce::ignoreUnused(g, bodyBounds);
}

void ModuleComponent::paintPortLabel(juce::Graphics& g,
                                     juce::Rectangle<float> portBounds,
                                     const Port& port,
                                     bool isInput)
{
    g.setColour(colourForPortKind(port.kind));
    g.fillEllipse(portBounds);
    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.drawEllipse(portBounds, 1.0f);

    g.setColour(juce::Colours::white.withAlpha(0.8f));
    g.setFont(juce::FontOptions(10.0f));

    const int labelWidth = isInput ? getLeftContentInset() - 16 : getRightContentInset() - 16;
    auto labelBounds = portBounds.withHeight(14.0f);
    if (isInput)
        labelBounds = { portBounds.getRight() + 4.0f,
                        portBounds.getY() - 1.0f,
                        static_cast<float>(juce::jmax(labelWidth, 20)),
                        14.0f };
    else
        labelBounds = { portBounds.getX() - 4.0f - static_cast<float>(juce::jmax(labelWidth, 20)),
                        portBounds.getY() - 1.0f,
                        static_cast<float>(juce::jmax(labelWidth, 20)),
                        14.0f };

    g.drawText(port.name,
               labelBounds.toNearestInt(),
               isInput ? juce::Justification::centredLeft : juce::Justification::centredRight,
               true);
}

void ModuleComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(0.5f);

    g.setColour(juce::Colour(0xff2a2f38));
    g.fillRoundedRectangle(bounds, 8.0f);

    g.setColour(juce::Colour(0xff3d4654));
    g.fillRoundedRectangle(bounds.removeFromTop(static_cast<float>(headerHeight)), 8.0f);

    auto titleBounds = getHeaderBounds().reduced(8, 0);
    if (canDelete_)
        titleBounds.removeFromLeft(deleteButtonSize + 8);

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.drawText(title_, titleBounds, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff5c6778));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 8.0f, 1.0f);

    paintBody(g, getBodyBounds());

    for (int i = 0; i < inputPortCount_; ++i)
        if (isInputPortShown(i))
            paintPortLabel(g, getPortBounds(true, i), inputs_[i], true);

    for (int i = 0; i < outputPortCount_; ++i)
        if (isOutputPortShown(i))
            paintPortLabel(g, getPortBounds(false, i), outputs_[i], false);

    {
        const float x = static_cast<float>(getWidth() - resizeHandleSize - 2);
        const float y = static_cast<float>(getHeight() - resizeHandleSize - 2);
        g.setColour(juce::Colours::white.withAlpha(0.25f));
        for (int i = 0; i < 3; ++i)
        {
            const float offset = static_cast<float>(i) * 3.0f;
            g.drawLine(x + offset,
                       y + resizeHandleSize - 2.0f,
                       x + resizeHandleSize - 2.0f,
                       y + offset,
                       1.2f);
        }
    }
}

void ModuleComponent::resized()
{
    auto header = getHeaderBounds();
    if (canDelete_)
        deleteButton_.setBounds(header.removeFromLeft(deleteButtonSize + 6)
                                    .withSizeKeepingCentre(deleteButtonSize, deleteButtonSize));

    resizer_.setBounds(getWidth() - resizeHandleSize,
                       getHeight() - resizeHandleSize,
                       resizeHandleSize,
                       resizeHandleSize);

    layoutBody(getContentBounds());
    notifyParentRepaint();
}

void ModuleComponent::mouseDown(const juce::MouseEvent& event)
{
    if (event.mods.isMiddleButtonDown() || event.mods.isAltDown())
        return;

    bringModuleToFront();

    const auto portHit = hitTestPort(event.position);

    if (event.mods.isPopupMenu())
    {
        juce::PopupMenu menu;
        const bool canDisconnect =
            portHit.has_value() && portHit->isInput && onInputDisconnectRequested_ != nullptr;

        if (canDisconnect)
            menu.addItem(2, "Disconnect cable");

        if (canDelete_)
            menu.addItem(1, "Delete module");

        if (menu.getNumItems() == 0)
            return;

        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                           [this, portHit, canDisconnect](int result)
                           {
                               if (result == 2 && canDisconnect)
                                   onInputDisconnectRequested_(moduleId_, portHit->portIndex);
                               else if (result == 1 && canDelete_ && onDeleteRequested_)
                                   onDeleteRequested_(moduleId_);
                           });
        return;
    }

    if (portHit.has_value())
    {
        draggingCable_ = true;
        if (onCableDragStarted_)
            onCableDragStarted_(moduleId_, *portHit);
        return;
    }

    draggingCable_ = false;
    dragger_.startDraggingComponent(this, event);
}

void ModuleComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (draggingCable_)
    {
        if (onCableDragMoved_)
            onCableDragMoved_(toCanvasPoint(event.position));
        return;
    }

    dragger_.dragComponent(this, event, &constrainer_);
    notifyParentRepaint();
}

void ModuleComponent::mouseUp(const juce::MouseEvent& event)
{
    if (draggingCable_)
    {
        draggingCable_ = false;
        if (onCableDragEnded_)
            onCableDragEnded_(toCanvasPoint(event.position));
        return;
    }
}
