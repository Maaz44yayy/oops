/*
  ==============================================================================
    DJAudioPlayer.h
    Handles audio playback, speed control, gain, 3-band EQ via JUCE DSP,
    and BPM estimation for a single deck.
  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class DJAudioPlayer : public juce::AudioSource
{
public:
    /** Constructor. Requires a shared AudioFormatManager. */
    DJAudioPlayer(juce::AudioFormatManager& formatManager);
    ~DJAudioPlayer() override;

    //==========================================================================
    // AudioSource overrides
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    //==========================================================================
    /** Load a track from a URL. */
    void loadURL(juce::URL audioURL);

    /** Set playback gain (0.0 – 1.0). */
    void setGain(double gain);

    /** Set playback speed ratio (0.0 – 5.0). */
    void setSpeed(double ratio);

    /** Set absolute position in seconds. */
    void setPosition(double posInSecs);

    /** Set position as a 0–1 fraction of total length. */
    void setPositionRelative(double pos);

    /** Start playback. */
    void start();

    /** Stop playback. */
    void stop();

    /** Returns true if the transport is currently playing. */
    bool isPlaying() const;

    /** Returns the current playhead position as a 0–1 fraction. */
    double getPositionRelative() const;

    /** Returns the total track length in seconds. */
    double getLengthInSeconds() const;

    /** Returns the current position in seconds. */
    double getCurrentPositionInSeconds() const;

    //==========================================================================
    // 3-Band EQ (R4)

    /** Set the low-band gain in dB (-24 to +24). */
    void setEQLow(float gainDb);

    /** Set the mid-band gain in dB (-24 to +24). */
    void setEQMid(float gainDb);

    /** Set the high-band gain in dB (-24 to +24). */
    void setEQHigh(float gainDb);

    /** Get the current low EQ gain in dB. */
    float getEQLow()  const { return eqLowDb; }

    /** Get the current mid EQ gain in dB. */
    float getEQMid()  const { return eqMidDb; }

    /** Get the current high EQ gain in dB. */
    float getEQHigh() const { return eqHighDb; }

    //==========================================================================
    // BPM (R5)

    /** Returns the estimated BPM of the loaded track, or 0 if not available. */
    float getEstimatedBPM() const { return estimatedBPM; }

private:
    /** Update all three IIR filter coefficients based on current dB values. */
    void updateEQFilters();

    /** Simple onset-based BPM estimator run after loading a file. */
    void estimateBPM(juce::URL audioURL);

    //==========================================================================
    juce::AudioFormatManager& formatManager;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioTransportSource transportSource;
    juce::ResamplingAudioSource resampleSource{ &transportSource, false, 2 };

    // DSP chain for 3-band EQ
    double currentSampleRate{ 44100.0 };

    using Filter     = juce::dsp::IIR::Filter<float>;
    using FilterCoef = juce::dsp::IIR::Coefficients<float>;
    using MonoChain  = juce::dsp::ProcessorChain<Filter, Filter, Filter>;

    MonoChain leftChain, rightChain;

    float eqLowDb { 0.0f };
    float eqMidDb { 0.0f };
    float eqHighDb{ 0.0f };

    float estimatedBPM{ 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DJAudioPlayer)
};
