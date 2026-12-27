#pragma once

#include "Modules/Output.h"
#include "Plugin/PluginProcessor.h"
#include "UI/ModuleComponent.h"

#include <memory>
#include <vector>

class OutputComponent final : public ModuleComponent
{
public:
    OutputComponent(ModularSynthProcessor& processor, int moduleId, Module& module);
    ~OutputComponent() override;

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
        return 4;
    }
    juce::Rectangle<float> getPortBounds(bool isInput, int portIndex) const override;
    bool isInputPortShown(int portIndex) const override;
    bool isOutputPortShown(int portIndex) const override;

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
        juce::Rectangle<float> amountJack;
        juce::Rectangle<int> knobBounds;
        juce::Rectangle<float> outJack;
    };

    class KnobLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        juce::Font getLabelFont(juce::Label&) override;
    };

    Output& output();
    const Output& output() const;
    int visibleChannelCount() const;
    int connectedChannelCount() const;
    void syncVisibleChannels();
    void addChannel();
    void removeChannel();
    void updateChannelVisibility();
    void applyPreferredSize(bool shrinking);
    juce::Point<int> preferredSizeForChannels(int channelCount) const;

    juce::Rectangle<float> getChannelArea() const;
    juce::Rectangle<float> getChannelCell(int channelIndex) const;
    ChannelLayout getChannelLayout(int channelIndex) const;
    int channelForInputPort(int portIndex) const;

    static constexpr int kChannelBandHeight = 196;
    static constexpr float kLabelHeight = 11.0f;
    static constexpr float kTextBoxHeight = 14.0f;
    static constexpr float kElementGap = 8.0f;
    static constexpr float kCellPadding = 6.0f;
    static constexpr int kAddButtonSize = 22;

    ModularSynthProcessor& processor_;
    int moduleId_ = -1;
    KnobLookAndFeel knobLookAndFeel_;
    std::vector<std::unique_ptr<juce::Slider>> amountKnobs_;
    juce::TextButton addChannelButton_{ "+" };
    juce::TextButton removeChannelButton_{ "-" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OutputComponent)
};
