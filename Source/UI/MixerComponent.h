#pragma once

#include "Modules/Mixer.h"
#include "Plugin/PluginProcessor.h"
#include "UI/ModuleComponent.h"

#include <memory>
#include <vector>

class MixerComponent final : public ModuleComponent
{
public:
    MixerComponent(ModularSynthProcessor& processor, int moduleId, Module& module);
    ~MixerComponent() override;

    void resized() override;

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
    struct ChannelLayout
    {
        juce::Rectangle<float> audioJack;
        juce::Rectangle<int> knobBounds;
    };

    class KnobLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        juce::Font getLabelFont(juce::Label&) override;
    };

    Mixer& mixer();
    const Mixer& mixer() const;
    int visibleChannelCount() const;
    int connectedChannelCount() const;
    void syncVisibleChannels();
    void addInputChannel();
    void removeInputChannel();
    void updateChannelVisibility();
    void applyPreferredSize(bool shrinking);
    juce::Point<int> preferredSizeForChannels(int channelCount) const;

    juce::Rectangle<float> getChannelArea() const;
    juce::Rectangle<float> getOutArea() const;
    juce::Rectangle<float> getChannelCell(int channelIndex) const;
    ChannelLayout getChannelLayout(int channelIndex) const;
    juce::Rectangle<float> getOutJack() const;
    juce::Rectangle<int> getOutKnobBounds() const;

    static constexpr int kChannelBandHeight = 168;
    static constexpr float kLabelHeight = 11.0f;
    static constexpr float kTextBoxHeight = 14.0f;
    static constexpr float kElementGap = 8.0f;
    static constexpr float kCellPadding = 6.0f;
    static constexpr float kOutStripHeight = 118.0f;
    static constexpr int kAddButtonSize = 22;

    ModularSynthProcessor& processor_;
    int moduleId_ = -1;
    KnobLookAndFeel knobLookAndFeel_;
    std::vector<std::unique_ptr<juce::Slider>> levelKnobs_;
    juce::Slider outLevelKnob_;
    juce::TextButton addInputButton_{ "+" };
    juce::TextButton removeInputButton_{ "-" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerComponent)
};
