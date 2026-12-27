#include "UI/ModularCanvas.h"

#include "UI/ModuleComponentFactory.h"

#include <cmath>
#include <limits>

namespace
{
juce::Colour cableColourForKind(PortKind kind)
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

float distanceToCubic(juce::Point<float> point,
                      juce::Point<float> p0,
                      juce::Point<float> p1,
                      juce::Point<float> p2,
                      juce::Point<float> p3)
{
    float best = std::numeric_limits<float>::max();
    constexpr int steps = 24;

    for (int i = 0; i <= steps; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        const float u = 1.0f - t;
        const auto sample = p0 * (u * u * u) + p1 * (3.0f * u * u * t) + p2 * (3.0f * u * t * t)
                            + p3 * (t * t * t);
        best = std::min(best, sample.getDistanceFrom(point));
    }

    return best;
}
} // namespace

ModularCanvas::Content::Content(ModularCanvas& owner) : owner_(owner) {}

void ModularCanvas::Content::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1b1f27));

    g.setColour(juce::Colour(0xff232833));
    for (int x = 0; x < getWidth(); x += 24)
        g.drawVerticalLine(x, 0.0f, static_cast<float>(getHeight()));
    for (int y = 0; y < getHeight(); y += 24)
        g.drawHorizontalLine(y, 0.0f, static_cast<float>(getWidth()));
}

void ModularCanvas::Content::paintOverChildren(juce::Graphics& g)
{
    owner_.drawCables(g);
}

ModularCanvas::ModularCanvas(ModularSynthProcessor& processor)
    : processor_(processor)
    , content_(*this)
{
    setWantsKeyboardFocus(true);
    addAndMakeVisible(content_);
    content_.setBounds(0, 0, contentWidth, contentHeight);
    content_.addMouseListener(this, true);
    applyViewTransform();
    rebuildModuleComponents();
}

ModularCanvas::~ModularCanvas()
{
    content_.removeMouseListener(this);
}

void ModularCanvas::applyViewTransform()
{
    // content -> view: (x, y) => (x * zoom + pan.x, y * zoom + pan.y)
    content_.setTransform(juce::AffineTransform(zoom_, 0.0f, pan_.x, 0.0f, zoom_, pan_.y));
    repaint();
}

juce::Point<float> ModularCanvas::toViewPoint(const juce::MouseEvent& event) const
{
    // Screen space avoids transform confusion when the event originates on content_/children.
    return getLocalPoint(nullptr, event.getScreenPosition().toFloat());
}

juce::Point<float> ModularCanvas::viewToContent(juce::Point<float> viewPoint) const
{
    if (zoom_ <= 0.0f)
        return viewPoint;

    return { (viewPoint.x - pan_.x) / zoom_, (viewPoint.y - pan_.y) / zoom_ };
}

void ModularCanvas::zoomAt(juce::Point<float> viewPoint, float factor)
{
    const auto contentPoint = viewToContent(viewPoint);
    const float newZoom = juce::jlimit(minZoom, maxZoom, zoom_ * factor);

    if (juce::approximatelyEqual(newZoom, zoom_))
        return;

    zoom_ = newZoom;
    // Keep the same content point under the cursor after zooming.
    pan_ = { viewPoint.x - contentPoint.x * zoom_, viewPoint.y - contentPoint.y * zoom_ };
    applyViewTransform();
}

void ModularCanvas::refreshFromGraph()
{
    storeModuleBounds();
    rebuildModuleComponents();
}

int ModularCanvas::addModuleFromTypeId(const juce::String& typeId)
{
    return addModuleFromTypeIdAt(typeId, nextSpawnPosition());
}

int ModularCanvas::addModuleFromTypeIdAt(const juce::String& typeId, juce::Point<int> contentPosition)
{
    const int moduleId = processor_.addModuleByTypeId(typeId);
    if (moduleId < 0)
        return -1;

    moduleBounds_[moduleId] = { contentPosition.x, contentPosition.y, 0, 0 };
    ++spawnIndex_;
    refreshFromGraph();
    return moduleId;
}

void ModularCanvas::removeModuleFromCanvas(int moduleId)
{
    if (const Module* module = processor_.getModularGraph().findModule(moduleId))
        if (module->hostOutputChannelCount() > 0)
            return;

    if (!processor_.removeModule(moduleId))
        return;

    moduleBounds_.erase(moduleId);
    if (hoveredCable_.has_value()
        && (hoveredCable_->sourceModuleId == moduleId || hoveredCable_->destModuleId == moduleId))
        hoveredCable_.reset();

    refreshFromGraph();
}

void ModularCanvas::storeModuleBounds()
{
    for (const auto& component : moduleComponents_)
        moduleBounds_[component->getModuleId()] = component->getBounds();
}

juce::Point<int> ModularCanvas::nextSpawnPosition() const
{
    constexpr int startX = 48;
    constexpr int startY = 56;
    constexpr int stepX = 260;
    constexpr int stepY = 40;

    return { startX + (spawnIndex_ % 3) * stepX, startY + (spawnIndex_ / 3) * stepY };
}

void ModularCanvas::wireModuleComponent(ModuleComponent& component)
{
    component.setCableDragCallbacks(
        [this](int moduleId, PortHit port) { beginCableDrag(moduleId, port); },
        [this](juce::Point<float> contentPoint) { updateCableDrag(contentPoint); },
        [this](juce::Point<float> contentPoint) { endCableDrag(contentPoint); });

    component.setOnInputDisconnectRequested(
        [this](int moduleId, int portIndex) { disconnectInputPort(moduleId, portIndex); });

    component.setOnDeleteRequested(
        [this](int moduleId) { removeModuleFromCanvas(moduleId); });
}

void ModularCanvas::rebuildModuleComponents()
{
    moduleComponents_.clear();

    auto& graph = processor_.getModularGraph();

    for (int moduleId : graph.moduleIds())
    {
        Module* module = graph.findModule(moduleId);
        if (module == nullptr)
            continue;

        auto component = ModuleComponentFactory::create(processor_, moduleId, *module);
        wireModuleComponent(*component);

        if (auto it = moduleBounds_.find(moduleId); it != moduleBounds_.end())
        {
            auto bounds = it->second;
            if (bounds.getWidth() > 0 && bounds.getHeight() > 0)
                component->setBounds(bounds);
            else
                component->setTopLeftPosition(bounds.getPosition());
        }
        else
        {
            const auto position = nextSpawnPosition();
            component->setTopLeftPosition(position);
            moduleBounds_[moduleId] = component->getBounds();
            ++spawnIndex_;
        }

        content_.addAndMakeVisible(*component);
        moduleComponents_.push_back(std::move(component));
    }

    content_.repaint();
}

ModuleComponent* ModularCanvas::findModuleComponent(int moduleId) const
{
    for (const auto& component : moduleComponents_)
        if (component->getModuleId() == moduleId)
            return component.get();

    return nullptr;
}

std::optional<PortHit> ModularCanvas::findPortAtContentPoint(juce::Point<float> contentPoint,
                                                             int* moduleIdOut) const
{
    for (const auto& component : moduleComponents_)
    {
        const auto localPoint = contentPoint - component->getBounds().toFloat().getTopLeft();
        if (auto hit = component->hitTestPort(localPoint))
        {
            if (moduleIdOut != nullptr)
                *moduleIdOut = component->getModuleId();
            return hit;
        }
    }

    return std::nullopt;
}

bool ModularCanvas::connectionsEqual(const Connection& a, const Connection& b) const
{
    return a.sourceModuleId == b.sourceModuleId && a.sourcePortIndex == b.sourcePortIndex
           && a.destModuleId == b.destModuleId && a.destPortIndex == b.destPortIndex;
}

juce::Path ModularCanvas::makeCablePath(juce::Point<float> start, juce::Point<float> end) const
{
    const float dx = std::abs(end.x - start.x) * 0.45f;
    juce::Path cable;
    cable.startNewSubPath(start);
    cable.cubicTo({ start.x + dx, start.y }, { end.x - dx, end.y }, end);
    return cable;
}

std::optional<Connection> ModularCanvas::findCableNearContentPoint(
    juce::Point<float> contentPoint) const
{
    const float hitThreshold = 8.0f / zoom_;
    float bestDistance = hitThreshold;
    std::optional<Connection> best;

    for (const Connection& connection : processor_.getModularGraph().connections())
    {
        auto* source = findModuleComponent(connection.sourceModuleId);
        auto* dest = findModuleComponent(connection.destModuleId);

        if (source == nullptr || dest == nullptr)
            continue;

        if (connection.sourcePortIndex >= source->getNumOutputPorts()
            || connection.destPortIndex >= dest->getNumInputPorts())
            continue;

        const auto start = source->getPortCentreInParent(false, connection.sourcePortIndex);
        const auto end = dest->getPortCentreInParent(true, connection.destPortIndex);
        const float dx = std::abs(end.x - start.x) * 0.45f;
        const float distance = distanceToCubic(
            contentPoint, start, { start.x + dx, start.y }, { end.x - dx, end.y }, end);

        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = connection;
        }
    }

    return best;
}

void ModularCanvas::updateHoveredCable(juce::Point<float> contentPoint)
{
    auto next = findCableNearContentPoint(contentPoint);
    const bool changed =
        hoveredCable_.has_value() != next.has_value()
        || (hoveredCable_.has_value() && next.has_value()
            && !connectionsEqual(*hoveredCable_, *next));

    if (!changed)
        return;

    hoveredCable_ = next;
    content_.repaint();
}

void ModularCanvas::drawCable(juce::Graphics& g,
                              juce::Point<float> start,
                              juce::Point<float> end,
                              PortKind kind,
                              bool highlighted) const
{
    auto colour = cableColourForKind(kind);
    g.setColour(highlighted ? colour.brighter(0.35f) : colour.withAlpha(0.9f));
    g.strokePath(makeCablePath(start, end),
                 juce::PathStrokeType(highlighted ? 3.6f : 2.2f));
}

void ModularCanvas::drawCables(juce::Graphics& g) const
{
    for (const Connection& connection : processor_.getModularGraph().connections())
    {
        auto* source = findModuleComponent(connection.sourceModuleId);
        auto* dest = findModuleComponent(connection.destModuleId);

        if (source == nullptr || dest == nullptr)
            continue;

        if (connection.sourcePortIndex >= source->getNumOutputPorts()
            || connection.destPortIndex >= dest->getNumInputPorts())
            continue;

        const auto start = source->getPortCentreInParent(false, connection.sourcePortIndex);
        const auto end = dest->getPortCentreInParent(true, connection.destPortIndex);
        const auto kind = source->getPortKind(false, connection.sourcePortIndex);
        const bool highlighted =
            hoveredCable_.has_value() && connectionsEqual(*hoveredCable_, connection);
        drawCable(g, start, end, kind, highlighted);
    }

    if (cableDrag_.active)
    {
        if (auto* source = findModuleComponent(cableDrag_.moduleId))
        {
            const auto start =
                source->getPortCentreInParent(cableDrag_.isInput, cableDrag_.portIndex);
            drawCable(g, start, cableDrag_.endPoint, cableDrag_.kind, true);
        }
    }
}

void ModularCanvas::beginCableDrag(int moduleId, PortHit port)
{
    auto* component = findModuleComponent(moduleId);
    const auto startPoint = component != nullptr
                                ? component->getPortCentreInParent(port.isInput, port.portIndex)
                                : juce::Point<float>();

    if (port.isInput)
    {
        const auto connections = processor_.getModularGraph().connections();
        for (const auto& connection : connections)
        {
            if (connection.destModuleId == moduleId && connection.destPortIndex == port.portIndex)
            {
                processor_.disconnectModules(connection);
                cableDrag_ = { true,
                               connection.sourceModuleId,
                               false,
                               connection.sourcePortIndex,
                               port.kind,
                               startPoint };
                content_.repaint();
                return;
            }
        }
    }

    cableDrag_ = { true, moduleId, port.isInput, port.portIndex, port.kind, startPoint };
    content_.repaint();
}

void ModularCanvas::updateCableDrag(juce::Point<float> contentPoint)
{
    if (!cableDrag_.active)
        return;

    cableDrag_.endPoint = contentPoint;
    content_.repaint();
}

void ModularCanvas::endCableDrag(juce::Point<float> contentPoint)
{
    if (!cableDrag_.active)
        return;

    int targetModuleId = -1;
    auto target = findPortAtContentPoint(contentPoint, &targetModuleId);

    if (target.has_value() && targetModuleId >= 0)
    {
        Connection connection;

        if (!cableDrag_.isInput && target->isInput)
        {
            connection = { cableDrag_.moduleId, cableDrag_.portIndex, targetModuleId,
                           target->portIndex };
        }
        else if (cableDrag_.isInput && !target->isInput)
        {
            connection = { targetModuleId, target->portIndex, cableDrag_.moduleId,
                           cableDrag_.portIndex };
        }

        if (connection.sourceModuleId >= 0)
            processor_.connectModules(connection);
    }

    cableDrag_ = {};
    refreshFromGraph();
}

void ModularCanvas::disconnectInputPort(int moduleId, int portIndex)
{
    if (processor_.disconnectInput(moduleId, portIndex))
        refreshFromGraph();
}

void ModularCanvas::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff14171d));

    if (isDragHovering_)
    {
        g.setColour(juce::Colour(0xff4fc3f7).withAlpha(0.12f));
        g.fillRect(getLocalBounds());
        g.setColour(juce::Colour(0xff4fc3f7).withAlpha(0.65f));
        g.drawRect(getLocalBounds(), 2);
    }
}

bool ModularCanvas::isInterestedInDragSource(const SourceDetails& dragSourceDetails)
{
    return dragSourceDetails.description.isString()
           && dragSourceDetails.description.toString().isNotEmpty();
}

void ModularCanvas::itemDragEnter(const SourceDetails&)
{
    isDragHovering_ = true;
    repaint();
}

void ModularCanvas::itemDragMove(const SourceDetails&) {}

void ModularCanvas::itemDragExit(const SourceDetails&)
{
    isDragHovering_ = false;
    repaint();
}

void ModularCanvas::itemDropped(const SourceDetails& dragSourceDetails)
{
    isDragHovering_ = false;
    repaint();

    const auto typeId = dragSourceDetails.description.toString();
    if (typeId.isEmpty())
        return;

    const auto contentPos = viewToContent(dragSourceDetails.localPosition.toFloat()).toInt();
    addModuleFromTypeIdAt(typeId, contentPos);
}

void ModularCanvas::resized() {}

void ModularCanvas::mouseDown(const juce::MouseEvent& event)
{
    const bool clickedModule = dynamic_cast<ModuleComponent*>(event.eventComponent) != nullptr
                               || event.eventComponent->findParentComponentOfClass<ModuleComponent>()
                                      != nullptr;

    const bool panGesture = event.mods.isMiddleButtonDown()
                            || (event.mods.isLeftButtonDown() && event.mods.isAltDown())
                            || (event.mods.isLeftButtonDown() && !clickedModule);

    if (!panGesture)
        return;

    isPanning_ = true;
    panDragStart_ = toViewPoint(event);
    panOrigin_ = pan_;
}

void ModularCanvas::mouseDrag(const juce::MouseEvent& event)
{
    if (!isPanning_)
        return;

    const auto current = toViewPoint(event);
    pan_ = panOrigin_ + (current - panDragStart_);
    applyViewTransform();
}

void ModularCanvas::mouseUp(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    isPanning_ = false;
}

void ModularCanvas::mouseMove(const juce::MouseEvent& event)
{
    if (cableDrag_.active || isPanning_)
        return;

    updateHoveredCable(viewToContent(toViewPoint(event)));
}

void ModularCanvas::mouseExit(const juce::MouseEvent& event)
{
    const auto viewPoint = toViewPoint(event);
    if (getLocalBounds().toFloat().contains(viewPoint))
        return;

    if (hoveredCable_.has_value())
    {
        hoveredCable_.reset();
        content_.repaint();
    }
}

void ModularCanvas::mouseWheelMove(const juce::MouseEvent& event,
                                   const juce::MouseWheelDetails& wheel)
{
    const auto viewPoint = toViewPoint(event);

    // Cmd/Ctrl + scroll zooms about the cursor; plain scroll pans.
    if (event.mods.isCommandDown())
    {
        const bool overSlider = dynamic_cast<juce::Slider*>(event.eventComponent) != nullptr;
        if (overSlider)
            return;

        const float factor = wheel.deltaY > 0.0f ? 1.1f : (1.0f / 1.1f);
        zoomAt(viewPoint, factor);
        return;
    }

    constexpr float panScale = 48.0f;
    pan_.x += wheel.deltaX * panScale;
    pan_.y += wheel.deltaY * panScale;
    applyViewTransform();
}

void ModularCanvas::mouseMagnify(const juce::MouseEvent& event, float scaleFactor)
{
    if (scaleFactor <= 0.0f || juce::approximatelyEqual(scaleFactor, 1.0f))
        return;

    zoomAt(toViewPoint(event), scaleFactor);
}
