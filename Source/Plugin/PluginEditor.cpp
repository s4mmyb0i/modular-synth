#include "PluginEditor.h"
#include "PluginProcessor.h"

//==============================================================================
ModularSynthEditor::ModularSynthEditor(ModularSynthProcessor& p)
    : AudioProcessorEditor(&p)
    , processorRef(p)
    , canvas_(p)
{
    juce::ignoreUnused(processorRef);

    browser_.setOnModuleChosen([this](juce::String typeId)
                               { canvas_.addModuleFromTypeId(typeId); });

    addAndMakeVisible(browser_);
    addAndMakeVisible(canvas_);
    setSize(980, 560);
    setResizable(true, true);
    setResizeLimits(800, 440, 1800, 1200);
}

ModularSynthEditor::~ModularSynthEditor() {}

//==============================================================================
void ModularSynthEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff14171d));
}

void ModularSynthEditor::resized()
{
    auto bounds = getLocalBounds();
    browser_.setBounds(bounds.removeFromLeft(220));
    canvas_.setBounds(bounds);
}
