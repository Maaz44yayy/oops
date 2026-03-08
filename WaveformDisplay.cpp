/*
  ==============================================================================
    WaveformDisplay.cpp
  ==============================================================================
*/

#include "WaveformDisplay.h"

WaveformDisplay::WaveformDisplay(juce::AudioFormatManager& formatManager,
                                 juce::AudioThumbnailCache& cacheToUse)
    : audioThumb(1000, formatManager, cacheToUse)
{
    audioThumb.addChangeListener(this);
}

WaveformDisplay::~WaveformDisplay() {}

void WaveformDisplay::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0d0d1f));
    g.setColour(juce::Colours::orange.withAlpha(0.5f));
    g.drawRect(getLocalBounds(), 1);

    if (fileLoaded)
    {
        // Draw waveform
        g.setColour(juce::Colour(0xff4a90d9).withAlpha(0.85f));
        audioThumb.drawChannel(g, getLocalBounds(), 0,
                               audioThumb.getTotalLength(), 0, 1.0f);

        // Draw playhead
        g.setColour(juce::Colours::orange);
        int x = static_cast<int>(position * getWidth());
        g.drawLine(static_cast<float>(x), 0.0f,
                   static_cast<float>(x), static_cast<float>(getHeight()), 2.0f);
    }
    else
    {
        g.setColour(juce::Colours::grey);
        g.setFont(14.0f);
        g.drawText("Drop a file or press LOAD", getLocalBounds(),
                   juce::Justification::centred);
    }
}

void WaveformDisplay::resized() {}

void WaveformDisplay::changeListenerCallback(juce::ChangeBroadcaster*)
{
    repaint();
}

void WaveformDisplay::loadURL(juce::URL audioURL)
{
    audioThumb.clear();
    fileLoaded = audioThumb.setSource(new juce::URLInputSource(audioURL));
    repaint();
}

void WaveformDisplay::setPositionRelative(double pos)
{
    if (pos != position)
    {
        position = pos;
        repaint();
    }
}
