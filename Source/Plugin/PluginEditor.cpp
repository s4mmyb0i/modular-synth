#include "PluginEditor.h"
#include "PluginProcessor.h"

//==============================================================================
ModularSynthEditor::ModularSynthEditor(ModularSynthProcessor& p)
    : AudioProcessorEditor(&p)
    , processorRef(p)
    , canvas_(p)
{
    juce::ignoreUnused(processorRef);
    addAndMakeVisible(canvas_);
    setSize(780, 480);
    setResizable(true, true);
    setResizeLimits(640, 400, 1600, 1000);
}

ModularSynthEditor::~ModularSynthEditor() {}

//==============================================================================
void ModularSynthEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff14171d));
}

void ModularSynthEditor::resized()
{
    canvas_.setBounds(getLocalBounds());
}
