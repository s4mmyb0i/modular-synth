#pragma once

#include "Plugin/PluginProcessor.h"
#include "UI/ModuleComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <vector>

class ModularCanvas final : public juce::Component
{
public:
    explicit ModularCanvas(ModularSynthProcessor& processor);
    ~ModularCanvas() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void rebuildModuleComponents();
    ModuleComponent* findModuleComponent(int moduleId) const;
    void drawCables(juce::Graphics& g) const;

    ModularSynthProcessor& processor_;
    std::vector<std::unique_ptr<ModuleComponent>> moduleComponents_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModularCanvas)
};
