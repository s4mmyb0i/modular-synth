#pragma once

#include "Engine/Connection.h"
#include "Plugin/PluginProcessor.h"
#include "UI/ModuleComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

class ModularCanvas final : public juce::Component, public juce::DragAndDropTarget
{
public:
    explicit ModularCanvas(ModularSynthProcessor& processor);
    ~ModularCanvas() override;

    void refreshFromGraph();
    int addModuleFromTypeId(const juce::String& typeId);
    int addModuleFromTypeIdAt(const juce::String& typeId, juce::Point<int> contentPosition);
    void removeModuleFromCanvas(int moduleId);

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event,
                        const juce::MouseWheelDetails& wheel) override;
    void mouseMagnify(const juce::MouseEvent& event, float scaleFactor) override;

    bool isInterestedInDragSource(const SourceDetails& dragSourceDetails) override;
    void itemDragEnter(const SourceDetails& dragSourceDetails) override;
    void itemDragMove(const SourceDetails& dragSourceDetails) override;
    void itemDragExit(const SourceDetails& dragSourceDetails) override;
    void itemDropped(const SourceDetails& dragSourceDetails) override;

private:
    class Content final : public juce::Component
    {
    public:
        explicit Content(ModularCanvas& owner);

        void paint(juce::Graphics& g) override;
        void paintOverChildren(juce::Graphics& g) override;

    private:
        ModularCanvas& owner_;
    };

    struct CableDragState
    {
        bool active = false;
        int moduleId = -1;
        bool isInput = false;
        int portIndex = 0;
        PortKind kind = PortKind::audio;
        juce::Point<float> endPoint;
    };

    void rebuildModuleComponents();
    void storeModuleBounds();
    void applyViewTransform();
    void zoomAt(juce::Point<float> viewPoint, float factor);
    juce::Point<float> toViewPoint(const juce::MouseEvent& event) const;
    juce::Point<float> viewToContent(juce::Point<float> viewPoint) const;
    juce::Point<int> nextSpawnPosition() const;
    ModuleComponent* findModuleComponent(int moduleId) const;
    std::optional<PortHit> findPortAtContentPoint(juce::Point<float> contentPoint,
                                                  int* moduleIdOut) const;
    std::optional<Connection> findCableNearContentPoint(juce::Point<float> contentPoint) const;
    void updateHoveredCable(juce::Point<float> contentPoint);
    bool connectionsEqual(const Connection& a, const Connection& b) const;
    juce::Path makeCablePath(juce::Point<float> start, juce::Point<float> end) const;
    void drawCables(juce::Graphics& g) const;
    void drawCable(juce::Graphics& g,
                   juce::Point<float> start,
                   juce::Point<float> end,
                   PortKind kind,
                   bool highlighted) const;
    void beginCableDrag(int moduleId, PortHit port);
    void updateCableDrag(juce::Point<float> contentPoint);
    void endCableDrag(juce::Point<float> contentPoint);
    void disconnectInputPort(int moduleId, int portIndex);
    void wireModuleComponent(ModuleComponent& component);

    ModularSynthProcessor& processor_;
    Content content_;
    std::vector<std::unique_ptr<ModuleComponent>> moduleComponents_;
    std::unordered_map<int, juce::Rectangle<int>> moduleBounds_;
    CableDragState cableDrag_;
    std::optional<Connection> hoveredCable_;
    bool isDragHovering_ = false;
    float zoom_ = 1.0f;
    juce::Point<float> pan_ { 0.0f, 0.0f };
    bool isPanning_ = false;
    juce::Point<float> panDragStart_;
    juce::Point<float> panOrigin_;
    int spawnIndex_ = 0;

    static constexpr float minZoom = 0.25f;
    static constexpr float maxZoom = 3.0f;
    static constexpr int contentWidth = 4000;
    static constexpr int contentHeight = 3000;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModularCanvas)
};
