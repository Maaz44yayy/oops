/*
  ==============================================================================
    MainComponent.h
    Top-level component containing two decks, a music library, and EQ
    persistence management.
  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DJAudioPlayer.h"
#include "DeckGUI.h"
#include "PlaylistComponent.h"

class MainComponent : public juce::AudioAppComponent
{
public:
    MainComponent();
    ~MainComponent() override;

    //==========================================================================
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    /** Save EQ settings for both decks to disk. */
    void saveEQState();

    /** Load EQ settings for both decks from disk. */
    void loadEQState();

    /** Returns the EQ state XML file path. */
    juce::File getEQFile() const;

    //==========================================================================
    juce::AudioFormatManager formatManager;
    juce::AudioThumbnailCache thumbCache{ 100 };

    DJAudioPlayer player1{ formatManager };
    DJAudioPlayer player2{ formatManager };

    DeckGUI deckGUI1{ &player1, formatManager, thumbCache, "deck1" };
    DeckGUI deckGUI2{ &player2, formatManager, thumbCache, "deck2" };

    PlaylistComponent playlistComponent{ &player1, &player2,
                                         &deckGUI1.getWaveformDisplay(),
                                         &deckGUI2.getWaveformDisplay(),
                                         formatManager };

    juce::MixerAudioSource mixerSource;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
