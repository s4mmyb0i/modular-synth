#pragma once

#include "Modules/ModuleRegistry.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>

class ModuleBrowser final : public juce::Component,
                            private juce::ListBoxModel,
                            private juce::TextEditor::Listener
{
public:
    ModuleBrowser();
    ~ModuleBrowser() override = default;

    void setOnModuleChosen(std::function<void(juce::String typeId)> callback);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void refreshFilteredList();

    int getNumRows() override;
    void paintListBoxItem(
        int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
    void selectedRowsChanged(int lastRowSelected) override;
    juce::var getDragSourceDescription(const juce::SparseSet<int>& rowsToDescribe) override;

    void textEditorTextChanged(juce::TextEditor&) override;

    juce::Label titleLabel_;
    juce::TextEditor searchBox_;
    juce::ListBox listBox_;
    juce::TextButton addButton_;
    std::vector<const ModuleDescriptor*> filtered_;
    std::function<void(juce::String)> onModuleChosen_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModuleBrowser)
};
