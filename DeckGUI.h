/*
  ==============================================================================
    DeckGUI.h
    A single deck's user interface: transport controls, waveform, volume/speed
    sliders, 8 hot-cue buttons, EQ panel, and BPM display.
  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DJAudioPlayer.h"
#include "WaveformDisplay.h"
#include "EQComponent.h"

class DeckGUI : public juce::Component,
                public juce::Button::Listener,
                public juce::Slider::Listener,
                public juce::FileDragAndDropTarget,
                public juce::Timer
{
public:
    /**
     * Constructor.
     * @param player           The DJAudioPlayer this deck controls.
     * @param formatManager    Shared format manager for waveform rendering.
     * @param cacheToUse       Shared thumbnail cache.
     * @param deckId           Unique identifier string, e.g. "deck1".
     */
    DeckGUI(DJAudioPlayer* player,
            juce::AudioFormatManager& formatManager,
            juce::AudioThumbnailCache& cacheToUse,
            const juce::String& deckId);

    ~DeckGUI() override;

    //==========================================================================
    void paint(juce::Graphics& g) override;
    void resized() override;

    /** Button::Listener callback. */
    void buttonClicked(juce::Button* button) override;

    /** Slider::Listener callback. */
    void sliderValueChanged(juce::Slider* slider) override;

    /** FileDragAndDropTarget callbacks. */
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    /** Timer callback – updates playhead and BPM label. */
    void timerCallback() override;

    /** Load a file from an external source (e.g. playlist). */
    void loadFile(const juce::URL& url);

    /** Returns the waveform display (used by PlaylistComponent). */
    WaveformDisplay& getWaveformDisplay() { return waveformDisplay; }

    //==========================================================================
    // Hot Cue persistence (R3D)

    /**
     * Save hot cue data for the currently loaded track into an XmlElement.
     * @return Owned XmlElement (caller responsible for deletion).
     */
    std::unique_ptr<juce::XmlElement> saveHotCues() const;

    /**
     * Load hot cue data for a given track path.
     * @param xml  The element to read (may be nullptr).
     */
    void loadHotCues(const juce::XmlElement* xml);

    /** Returns the file path of the currently loaded track. */
    juce::String getCurrentTrackPath() const { return currentTrackPath; }

private:
    static constexpr int NUM_HOT_CUES = 8;

    /** Save hot cues to the shared XML file on disk. */
    void saveHotCuesToDisk();

    /** Load hot cues from the shared XML file on disk for the current track. */
    void loadHotCuesFromDisk();

    /** Returns the hot-cue XML file path. */
    juce::File getHotCueFile() const;

    //==========================================================================
    DJAudioPlayer* player;
    juce::String   deckId;
    juce::String   currentTrackPath;

    // Transport buttons
    juce::TextButton playButton { "PLAY"  };
    juce::TextButton stopButton { "STOP"  };
    juce::TextButton loadButton { "LOAD"  };

    // Sliders
    juce::Slider volSlider;
    juce::Slider speedSlider;
    juce::Slider posSlider;

    juce::Label volLabel   { {}, "VOL"   };
    juce::Label speedLabel { {}, "SPEED" };
    juce::Label posLabel   { {}, "POS"   };

    // Waveform
    WaveformDisplay waveformDisplay;

    // Hot cues (R3)
    juce::TextButton hotCueButtons[NUM_HOT_CUES];
    juce::TextButton clearCuesButton { "Clear All Cues" };
    double           hotCueTimes[NUM_HOT_CUES];  // -1.0 = unset

    // EQ (R4)
    EQComponent eqComponent;

    // BPM label (R5)
    juce::Label bpmLabel;

    // Deck title label
    juce::Label deckLabel;

    juce::FileChooser fChooser{ "Select an audio file..." };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeckGUI)
};
