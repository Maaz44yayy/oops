/*
  ==============================================================================
    PlaylistComponent.h
    Music library component: displays tracks in a table, allows loading files,
    loading to decks, and persists the playlist via XML between sessions.
  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DJAudioPlayer.h"
#include "WaveformDisplay.h"

class PlaylistComponent : public juce::Component,
                          public juce::TableListBoxModel,
                          public juce::Button::Listener,
                          public juce::TextEditor::Listener
{
public:
    /**
     * Constructor.
     * @param player1         First deck player.
     * @param player2         Second deck player.
     * @param waveDisplay1    Waveform display for deck 1.
     * @param waveDisplay2    Waveform display for deck 2.
     * @param formatManager   Shared format manager for reading durations.
     */
    PlaylistComponent(DJAudioPlayer* player1,
                      DJAudioPlayer* player2,
                      WaveformDisplay* waveDisplay1,
                      WaveformDisplay* waveDisplay2,
                      juce::AudioFormatManager& formatManager);
    ~PlaylistComponent() override;

    //==========================================================================
    // Component overrides
    void paint(juce::Graphics& g) override;
    void resized() override;

    //==========================================================================
    // TableListBoxModel overrides
    int  getNumRows() override;
    void paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height,
                            bool rowIsSelected) override;
    void paintCell(juce::Graphics& g, int rowNumber, int columnId, int width, int height,
                   bool rowIsSelected) override;
    juce::Component* refreshComponentForCell(int rowNumber, int columnId, bool isSelected,
                                             juce::Component* existingComponentToUpdate) override;

    //==========================================================================
    // Button::Listener override
    void buttonClicked(juce::Button* button) override;

    //==========================================================================
    // TextEditor::Listener override (search)
    void textEditorTextChanged(juce::TextEditor& editor) override;

    //==========================================================================
    /** Save the current playlist to disk (XML). */
    void saveLibrary();

    /** Load the playlist from disk (XML). */
    void loadLibrary();

private:
    struct TrackInfo
    {
        juce::File   file;
        juce::String title;
        juce::String duration;
        juce::URL    url;
    };

    /** Parse a duration in seconds to a mm:ss string. */
    static juce::String formatDuration(double seconds);

    /** Add a file to the tracks list and resolve its duration. */
    void addTrack(const juce::File& file);

    /** Returns file path where library XML is persisted. */
    juce::File getLibraryFile() const;

    //==========================================================================
    DJAudioPlayer*          player1;
    DJAudioPlayer*          player2;
    WaveformDisplay*        waveDisplay1;
    WaveformDisplay*        waveDisplay2;
    juce::AudioFormatManager& formatManager;

    juce::TableListBox  tableComponent;
    juce::TextButton    addButton   { "Add Tracks" };
    juce::TextEditor    searchBox;

    std::vector<TrackInfo> tracks;        // full library
    std::vector<int>       filteredRows;  // indices into tracks after search

    juce::FileChooser fChooser{ "Select audio files..." };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaylistComponent)
};
