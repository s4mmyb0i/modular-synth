#pragma once

#include "Plugin/PluginProcessor.h"
#include "UI/ModuleComponent.h"

class OscillatorComponent final : public ModuleComponent
{
public:
    OscillatorComponent(ModularSynthProcessor& processor, int moduleId, Module& module);
    ~OscillatorComponent() override;

protected:
    int getLeftContentInset() const override
    {
        return 8;
    }
    int getRightContentInset() const override
    {
        return 8;
    }
    int getPortRowCount() const override
    {
        return 3;
    }
    juce::Rectangle<float> getPortBounds(bool isInput, int portIndex) const override;

    void layoutBody(juce::Rectangle<int> bodyBounds) override;
    void paintBody(juce::Graphics& g, juce::Rectangle<int> bodyBounds) override;
    void paintPortLabel(juce::Graphics& g,
                        juce::Rectangle<float> portBounds,
                        const Port& port,
                        bool isInput) override;

private:
    struct Layout
    {
        juce::Rectangle<float> panel;
        juce::Rectangle<float> pitchJack;
        juce::Rectangle<float> fmJack;
        juce::Rectangle<int> knobBounds;
        juce::Rectangle<float> outJack;
    };

    class KnobLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        juce::Font getLabelFont(juce::Label&) override;
    };

    Layout getLayout() const;
    bool isPitchPatched() const;
    void updateFrequencyControl();

    static constexpr int kPitchInputIndex = 0;
    static constexpr int kModuleWidth = 150;
    static constexpr int kModuleHeight = 280;
    static constexpr float kLabelHeight = 11.0f;
    static constexpr float kTextBoxHeight = 14.0f;
    static constexpr float kElementGap = 8.0f;
    static constexpr float kPanelPadding = 8.0f;

    ModularSynthProcessor& processor_;
    int moduleId_ = -1;
    KnobLookAndFeel knobLookAndFeel_;
    juce::Slider frequencySlider_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OscillatorComponent)
};
