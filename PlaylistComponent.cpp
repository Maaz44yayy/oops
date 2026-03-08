/*
  ==============================================================================
    PlaylistComponent.cpp
  ==============================================================================
*/

#include "PlaylistComponent.h"

PlaylistComponent::PlaylistComponent(DJAudioPlayer* _player1,
                                     DJAudioPlayer* _player2,
                                     WaveformDisplay* _waveDisplay1,
                                     WaveformDisplay* _waveDisplay2,
                                     juce::AudioFormatManager& _formatManager)
    : player1(_player1), player2(_player2),
      waveDisplay1(_waveDisplay1), waveDisplay2(_waveDisplay2),
      formatManager(_formatManager)
{
    // Table setup
    tableComponent.getHeader().addColumn("Title",    1, 200);
    tableComponent.getHeader().addColumn("Duration", 2, 80);
    tableComponent.getHeader().addColumn("Deck 1",   3, 80);
    tableComponent.getHeader().addColumn("Deck 2",   4, 80);
    tableComponent.getHeader().addColumn("Remove",   5, 80);
    tableComponent.setModel(this);
    tableComponent.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff0f0f1a));
    addAndMakeVisible(tableComponent);

    // Add tracks button
    addButton.addListener(this);
    addButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2d2d5a));
    addAndMakeVisible(addButton);

    // Search box
    searchBox.setHint("Search tracks...");
    searchBox.addListener(this);
    searchBox.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff1a1a3a));
    searchBox.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    addAndMakeVisible(searchBox);

    loadLibrary();
}

PlaylistComponent::~PlaylistComponent()
{
    saveLibrary();
}

//==============================================================================
void PlaylistComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0a0a1a));
    g.setColour(juce::Colours::orange.withAlpha(0.4f));
    g.drawRect(getLocalBounds(), 1);

    g.setColour(juce::Colours::orange);
    g.setFont(juce::Font(14.0f, juce::Font::bold));
    g.drawText("MUSIC LIBRARY", getLocalBounds().removeFromTop(26),
               juce::Justification::centred);
}

void PlaylistComponent::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop(26); // title

    auto topBar = area.removeFromTop(30);
    searchBox .setBounds(topBar.removeFromLeft(getWidth() - 110).reduced(4, 3));
    addButton .setBounds(topBar.reduced(3));

    tableComponent.setBounds(area);
}

//==============================================================================
int PlaylistComponent::getNumRows() { return static_cast<int>(filteredRows.size()); }

void PlaylistComponent::paintRowBackground(juce::Graphics& g, int rowNumber,
                                           int /*w*/, int /*h*/, bool rowIsSelected)
{
    if (rowIsSelected)
        g.fillAll(juce::Colour(0xff3a3a6a));
    else if (rowNumber % 2 == 0)
        g.fillAll(juce::Colour(0xff131326));
    else
        g.fillAll(juce::Colour(0xff0f0f1f));
}

void PlaylistComponent::paintCell(juce::Graphics& g, int rowNumber, int columnId,
                                  int width, int height, bool /*rowIsSelected*/)
{
    g.setColour(juce::Colours::white);
    g.setFont(12.0f);

    if (rowNumber >= (int)filteredRows.size()) return;
    const auto& track = tracks[filteredRows[rowNumber]];

    juce::String text;
    if      (columnId == 1) text = track.title;
    else if (columnId == 2) text = track.duration;

    if (text.isNotEmpty())
        g.drawText(text, 4, 0, width - 4, height, juce::Justification::centredLeft);
}

juce::Component* PlaylistComponent::refreshComponentForCell(int rowNumber, int columnId,
                                                            bool /*isSelected*/,
                                                            juce::Component* existing)
{
    // Only columns 3, 4, 5 get button components
    if (columnId != 3 && columnId != 4 && columnId != 5)
    {
        delete existing;
        return nullptr;
    }

    if (rowNumber >= (int)filteredRows.size()) return existing;

    auto* btn = dynamic_cast<juce::TextButton*>(existing);
    if (btn == nullptr)
    {
        btn = new juce::TextButton();
        btn->addListener(this);
    }

    int trackIdx = filteredRows[rowNumber];

    if (columnId == 3)
    {
        btn->setButtonText("D1");
        btn->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1a6b3c));
        btn->setComponentID("D1_" + juce::String(trackIdx));
    }
    else if (columnId == 4)
    {
        btn->setButtonText("D2");
        btn->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1a3c6b));
        btn->setComponentID("D2_" + juce::String(trackIdx));
    }
    else // columnId == 5
    {
        btn->setButtonText("X");
        btn->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff6b1a1a));
        btn->setComponentID("RM_" + juce::String(trackIdx));
    }

    return btn;
}

//==============================================================================
void PlaylistComponent::buttonClicked(juce::Button* button)
{
    if (button == &addButton)
    {
        auto flags = juce::FileBrowserComponent::canSelectFiles |
                     juce::FileBrowserComponent::canSelectMultipleItems;
        fChooser.launchAsync(flags, [this](const juce::FileChooser& chooser)
        {
            for (auto& f : chooser.getResults())
                addTrack(f);
            tableComponent.updateContent();
            saveLibrary();
        });
        return;
    }

    juce::String id = button->getComponentID();
    if (id.startsWith("D1_") || id.startsWith("D2_") || id.startsWith("RM_"))
    {
        int trackIdx = id.fromFirstOccurrenceOf("_", false, false).getIntValue();
        if (trackIdx < 0 || trackIdx >= (int)tracks.size()) return;

        if (id.startsWith("D1_"))
        {
            player1->loadURL(tracks[trackIdx].url);
            waveDisplay1->loadURL(tracks[trackIdx].url);
        }
        else if (id.startsWith("D2_"))
        {
            player2->loadURL(tracks[trackIdx].url);
            waveDisplay2->loadURL(tracks[trackIdx].url);
        }
        else // RM_
        {
            tracks.erase(tracks.begin() + trackIdx);
            // Rebuild filteredRows
            textEditorTextChanged(searchBox);
            tableComponent.updateContent();
            saveLibrary();
        }
    }
}

void PlaylistComponent::textEditorTextChanged(juce::TextEditor& /*editor*/)
{
    juce::String query = searchBox.getText().toLowerCase();
    filteredRows.clear();

    for (int i = 0; i < (int)tracks.size(); ++i)
    {
        if (query.isEmpty() || tracks[i].title.toLowerCase().contains(query))
            filteredRows.push_back(i);
    }
    tableComponent.updateContent();
    tableComponent.repaint();
}

//==============================================================================
void PlaylistComponent::addTrack(const juce::File& file)
{
    // Avoid duplicates
    for (auto& t : tracks)
        if (t.file == file) return;

    TrackInfo info;
    info.file  = file;
    info.title = file.getFileNameWithoutExtension();
    info.url   = juce::URL{ file };

    // Resolve duration
    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(file));
    if (reader != nullptr)
    {
        double secs = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
        info.duration = formatDuration(secs);
    }
    else
    {
        info.duration = "--:--";
    }

    tracks.push_back(std::move(info));
    filteredRows.push_back(static_cast<int>(tracks.size()) - 1);
}

juce::String PlaylistComponent::formatDuration(double seconds)
{
    int total   = static_cast<int>(seconds);
    int minutes = total / 60;
    int secs    = total % 60;
    return juce::String(minutes) + ":" + (secs < 10 ? "0" : "") + juce::String(secs);
}

//==============================================================================
// Persistence (R2C)
//==============================================================================
juce::File PlaylistComponent::getLibraryFile() const
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
               .getChildFile("OtoDecks_Library.xml");
}

void PlaylistComponent::saveLibrary()
{
    juce::XmlElement root("Library");
    for (auto& t : tracks)
    {
        auto* entry = root.createNewChildElement("Track");
        entry->setAttribute("path", t.file.getFullPathName());
    }

    root.writeTo(getLibraryFile());
}

void PlaylistComponent::loadLibrary()
{
    auto libFile = getLibraryFile();
    if (!libFile.exists()) return;

    auto xml = juce::XmlDocument::parse(libFile);
    if (xml == nullptr || xml->getTagName() != "Library") return;

    for (auto* child : xml->getChildIterator())
    {
        juce::File f(child->getStringAttribute("path"));
        if (f.existsAsFile())
            addTrack(f);
    }
}
