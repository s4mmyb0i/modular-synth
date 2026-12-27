#include "UI/ModuleBrowser.h"

ModuleBrowser::ModuleBrowser()
{
    titleLabel_.setText("Modules", juce::dontSendNotification);
    titleLabel_.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    titleLabel_.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(titleLabel_);

    searchBox_.setTextToShowWhenEmpty("Search...", juce::Colours::grey);
    searchBox_.addListener(this);
    addAndMakeVisible(searchBox_);

    listBox_.setModel(this);
    listBox_.setRowHeight(28);
    listBox_.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff1b1f27));
    listBox_.setColour(juce::ListBox::outlineColourId, juce::Colour(0xff3d4654));
    addAndMakeVisible(listBox_);

    addButton_.setButtonText("Add");
    addButton_.onClick = [this]
    {
        const int row = listBox_.getSelectedRow();
        if (juce::isPositiveAndBelow(row, static_cast<int>(filtered_.size())) && onModuleChosen_)
            onModuleChosen_(filtered_[static_cast<size_t>(row)]->typeId);
    };
    addAndMakeVisible(addButton_);

    refreshFilteredList();
}

void ModuleBrowser::setOnModuleChosen(std::function<void(juce::String typeId)> callback)
{
    onModuleChosen_ = std::move(callback);
}

void ModuleBrowser::refreshFilteredList()
{
    filtered_.clear();
    const auto query = searchBox_.getText().trim().toLowerCase();

    for (const auto& descriptor : ModuleRegistry::all())
    {
        const juce::String name(descriptor.displayName);
        const juce::String typeId(descriptor.typeId);

        if (typeId == "output")
            continue;

        if (query.isEmpty() || name.toLowerCase().contains(query) ||
            typeId.toLowerCase().contains(query))
            filtered_.push_back(&descriptor);
    }

    listBox_.updateContent();
    listBox_.deselectAllRows();
    if (!filtered_.empty())
        listBox_.selectRow(0);

    addButton_.setEnabled(!filtered_.empty());
}

int ModuleBrowser::getNumRows()
{
    return static_cast<int>(filtered_.size());
}

void ModuleBrowser::paintListBoxItem(
    int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected)
{
    if (!juce::isPositiveAndBelow(rowNumber, static_cast<int>(filtered_.size())))
        return;

    if (rowIsSelected)
        g.fillAll(juce::Colour(0xff3d4654));

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(filtered_[static_cast<size_t>(rowNumber)]->displayName,
               10,
               0,
               width - 20,
               height,
               juce::Justification::centredLeft);
}

void ModuleBrowser::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
{
    if (juce::isPositiveAndBelow(row, static_cast<int>(filtered_.size())) && onModuleChosen_)
        onModuleChosen_(filtered_[static_cast<size_t>(row)]->typeId);
}

juce::var ModuleBrowser::getDragSourceDescription(const juce::SparseSet<int>& rowsToDescribe)
{
    if (rowsToDescribe.size() != 1)
        return {};

    const int row = rowsToDescribe[0];
    if (!juce::isPositiveAndBelow(row, static_cast<int>(filtered_.size())))
        return {};

    return juce::var(filtered_[static_cast<size_t>(row)]->typeId);
}

void ModuleBrowser::selectedRowsChanged(int)
{
    addButton_.setEnabled(listBox_.getSelectedRow() >= 0);
}

void ModuleBrowser::textEditorTextChanged(juce::TextEditor&)
{
    refreshFilteredList();
}

void ModuleBrowser::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff14171d));
    g.setColour(juce::Colour(0xff2a2f38));
    g.drawVerticalLine(getWidth() - 1, 0.0f, static_cast<float>(getHeight()));
}

void ModuleBrowser::resized()
{
    auto area = getLocalBounds().reduced(10);
    titleLabel_.setBounds(area.removeFromTop(24));
    area.removeFromTop(8);
    searchBox_.setBounds(area.removeFromTop(28));
    area.removeFromTop(8);
    addButton_.setBounds(area.removeFromBottom(28));
    area.removeFromBottom(8);
    listBox_.setBounds(area);
}
