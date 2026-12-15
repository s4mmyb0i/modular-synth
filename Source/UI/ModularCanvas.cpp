#include "UI/ModularCanvas.h"

#include "Engine/Connection.h"
#include "UI/ModuleComponentFactory.h"

#include <cmath>

ModularCanvas::ModularCanvas(ModularSynthProcessor& processor)
    : processor_(processor)
{
    rebuildModuleComponents();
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
        addAndMakeVisible(*component);
        moduleComponents_.push_back(std::move(component));
    }

    resized();
    repaint();
}

ModuleComponent* ModularCanvas::findModuleComponent(int moduleId) const
{
    for (const auto& component : moduleComponents_)
        if (component->getModuleId() == moduleId)
            return component.get();

    return nullptr;
}

void ModularCanvas::drawCables(juce::Graphics& g) const
{
    g.setColour(juce::Colour(0xff4fc3f7).withAlpha(0.85f));

    for (const Connection& connection : processor_.getModularGraph().connections())
    {
        auto* source = findModuleComponent(connection.sourceModuleId);
        auto* dest = findModuleComponent(connection.destModuleId);

        if (source == nullptr || dest == nullptr)
            continue;

        if (connection.sourcePortIndex >= source->getNumOutputPorts() ||
            connection.destPortIndex >= dest->getNumInputPorts())
            continue;

        const auto start = source->getPortCentreInParent(false, connection.sourcePortIndex);
        const auto end = dest->getPortCentreInParent(true, connection.destPortIndex);
        const float dx = std::abs(end.x - start.x) * 0.45f;

        juce::Path cable;
        cable.startNewSubPath(start);
        cable.cubicTo({ start.x + dx, start.y }, { end.x - dx, end.y }, end);
        g.strokePath(cable, juce::PathStrokeType(2.2f));
    }
}

void ModularCanvas::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1b1f27));

    g.setColour(juce::Colour(0xff232833));
    for (int x = 0; x < getWidth(); x += 24)
        g.drawVerticalLine(x, 0.0f, static_cast<float>(getHeight()));
    for (int y = 0; y < getHeight(); y += 24)
        g.drawHorizontalLine(y, 0.0f, static_cast<float>(getWidth()));

    drawCables(g);
}

void ModularCanvas::resized()
{
    int x = 48;
    constexpr int y = 56;
    constexpr int gap = 48;

    for (auto& component : moduleComponents_)
    {
        component->setTopLeftPosition(x, y);
        x += component->getWidth() + gap;
    }
}
