#pragma once

#include "Engine/Module.h"
#include "Engine/Port.h"

#include <juce_gui_basics/juce_gui_basics.h>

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
        return visibleInputs_;
    }
    int getNumOutputPorts() const noexcept
    {
        return visibleOutputs_;
    }

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;

protected:
    juce::Rectangle<int> getBodyBounds() const;
    static juce::Colour colourForPortKind(PortKind kind);

    virtual void layoutBody(juce::Rectangle<int> bodyBounds)
    {
        juce::ignoreUnused(bodyBounds);
    }
    virtual void paintBody(juce::Graphics& g, juce::Rectangle<int> bodyBounds);

private:
    juce::Rectangle<float> getPortBounds(bool isInput, int portIndex) const;
    int preferredHeight() const;

    int moduleId_ = -1;
    juce::String title_;
    int visibleInputs_ = 0;
    int visibleOutputs_ = 0;
    const Port* inputs_ = nullptr;
    const Port* outputs_ = nullptr;
    juce::ComponentDragger dragger_;
    juce::ComponentBoundsConstrainer constrainer_;

    static constexpr int headerHeight = 28;
    static constexpr int portRadius = 6;
    static constexpr int portSpacing = 22;
    static constexpr int portMargin = 18;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModuleComponent)
};
