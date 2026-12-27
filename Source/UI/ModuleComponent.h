#pragma once

#include "Engine/Module.h"
#include "Engine/Port.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <optional>

struct PortHit
{
    bool isInput = false;
    int portIndex = 0;
    PortKind kind = PortKind::audio;
};

class ModuleComponent : public juce::Component
{
public:
    ModuleComponent(int moduleId,
                    juce::String title,
                    const Module& module,
                    int visibleInputCount = -1,
                    int visibleOutputCount = -1);
    ~ModuleComponent() override = default;

    int getModuleId() const noexcept
    {
        return moduleId_;
    }

    juce::Point<float> getPortCentreInParent(bool isInput, int portIndex) const;
    int getNumInputPorts() const noexcept
    {
        return inputPortCount_;
    }
    int getNumOutputPorts() const noexcept
    {
        return outputPortCount_;
    }
    int getVisibleInputPorts() const noexcept
    {
        return visibleInputs_;
    }
    int getVisibleOutputPorts() const noexcept
    {
        return visibleOutputs_;
    }
    void setVisiblePortCounts(int inputCount, int outputCount);
    PortKind getPortKind(bool isInput, int portIndex) const;
    std::optional<PortHit> hitTestPort(juce::Point<float> localPoint) const;

    void setCableDragCallbacks(std::function<void(int moduleId, PortHit port)> onDragStarted,
                               std::function<void(juce::Point<float> canvasPoint)> onDragMoved,
                               std::function<void(juce::Point<float> canvasPoint)> onDragEnded);
    void setOnInputDisconnectRequested(std::function<void(int moduleId, int portIndex)> callback);
    void setOnDeleteRequested(std::function<void(int moduleId)> callback);
    void setOnBroughtToFront(std::function<void(int moduleId)> callback);

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

protected:
    class DeleteButton final : public juce::Button
    {
    public:
        DeleteButton();
        void paintButton(juce::Graphics& g, bool isMouseOverButton, bool isButtonDown) override;
    };

    juce::Rectangle<int> getBodyBounds() const;
    juce::Rectangle<int> getHeaderBounds() const;
    juce::Rectangle<int> getContentBounds() const;
    int getPreferredHeight() const;
    void setMinimumModuleSize(int width, int height);
    static juce::Colour colourForPortKind(PortKind kind);

    virtual int getLeftContentInset() const
    {
        return 56;
    }
    virtual int getRightContentInset() const
    {
        return 56;
    }
    virtual int getPortRowCount() const;
    virtual juce::Rectangle<float> getPortBounds(bool isInput, int portIndex) const;
    virtual float getChannelCentreY(int channelIndex, int channelCount) const;
    virtual bool isInputPortShown(int portIndex) const;
    virtual bool isOutputPortShown(int portIndex) const;

    virtual void layoutBody(juce::Rectangle<int> bodyBounds)
    {
        juce::ignoreUnused(bodyBounds);
    }
    virtual void paintBody(juce::Graphics& g, juce::Rectangle<int> bodyBounds);
    virtual void paintPortLabel(juce::Graphics& g,
                                juce::Rectangle<float> portBounds,
                                const Port& port,
                                bool isInput);

    int visibleInputs_ = 0;
    int visibleOutputs_ = 0;
    int inputPortCount_ = 0;
    int outputPortCount_ = 0;
    const Port* inputs_ = nullptr;
    const Port* outputs_ = nullptr;

    static constexpr int headerHeight = 28;
    static constexpr int portRadius = 6;
    static constexpr int portHitPadding = 6;
    static constexpr int minPortSpacing = 36;
    static constexpr int portMargin = 16;
    static constexpr int resizeHandleSize = 14;
    static constexpr int deleteButtonSize = 18;

private:
    juce::Point<float> toCanvasPoint(juce::Point<float> localPoint) const;
    void notifyParentRepaint();
    void bringModuleToFront();

    int moduleId_ = -1;
    juce::String title_;
    juce::ComponentDragger dragger_;
    juce::ComponentBoundsConstrainer constrainer_;
    juce::ResizableCornerComponent resizer_;
    DeleteButton deleteButton_;
    bool draggingCable_ = false;
    bool canDelete_ = true;

    std::function<void(int, PortHit)> onCableDragStarted_;
    std::function<void(juce::Point<float>)> onCableDragMoved_;
    std::function<void(juce::Point<float>)> onCableDragEnded_;
    std::function<void(int, int)> onInputDisconnectRequested_;
    std::function<void(int)> onDeleteRequested_;
    std::function<void(int)> onBroughtToFront_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModuleComponent)
};
