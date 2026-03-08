/*
  ==============================================================================
    WaveformDisplay.h
    Renders the audio waveform thumbnail and a playhead position indicator.
  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class WaveformDisplay : public juce::Component,
                        public juce::ChangeListener
{
public:
    /**
     * Constructor.
     * @param formatManager  Shared format manager.
     * @param cacheToUse     Shared thumbnail cache.
     */
    WaveformDisplay(juce::AudioFormatManager& formatManager,
                    juce::AudioThumbnailCache& cacheToUse);
    ~WaveformDisplay() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /** ChangeListener callback – repaints when thumbnail data changes. */
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    /** Load waveform data from a URL. */
    void loadURL(juce::URL audioURL);

    /** Set the playhead position as a 0–1 fraction. */
    void setPositionRelative(double pos);

private:
    juce::AudioThumbnail audioThumb;
    bool   fileLoaded{ false };
    double position  { 0.0  };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplay)
};
