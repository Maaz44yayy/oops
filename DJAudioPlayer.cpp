/*
  ==============================================================================
    DJAudioPlayer.cpp
  ==============================================================================
*/

#include "DJAudioPlayer.h"

DJAudioPlayer::DJAudioPlayer(juce::AudioFormatManager& _formatManager)
    : formatManager(_formatManager)
{
}

DJAudioPlayer::~DJAudioPlayer() {}

//==============================================================================
void DJAudioPlayer::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    currentSampleRate = sampleRate;

    transportSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
    resampleSource.prepareToPlay(samplesPerBlockExpected, sampleRate);

    // Prepare DSP chains
    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlockExpected);
    spec.numChannels      = 1;

    leftChain.prepare(spec);
    rightChain.prepare(spec);

    updateEQFilters();
}

void DJAudioPlayer::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    resampleSource.getNextAudioBlock(bufferToFill);

    // Apply EQ to each channel via DSP
    auto* buffer = bufferToFill.buffer;
    const int startSample = bufferToFill.startSample;
    const int numSamples  = bufferToFill.numSamples;

    if (buffer->getNumChannels() > 0)
    {
        juce::dsp::AudioBlock<float> leftBlock (buffer->getArrayOfWritePointers(),
                                                1, startSample, numSamples);
        juce::dsp::ProcessContextReplacing<float> leftCtx(leftBlock);
        leftChain.process(leftCtx);
    }

    if (buffer->getNumChannels() > 1)
    {
        float* rightPtr = buffer->getWritePointer(1, startSample);
        juce::dsp::AudioBlock<float> rightBlock(&rightPtr, 1, 0, numSamples);
        juce::dsp::ProcessContextReplacing<float> rightCtx(rightBlock);
        rightChain.process(rightCtx);
    }
}

void DJAudioPlayer::releaseResources()
{
    transportSource.releaseResources();
    resampleSource.releaseResources();
}

//==============================================================================
void DJAudioPlayer::loadURL(juce::URL audioURL)
{
    auto* reader = formatManager.createReaderFor(audioURL.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)));
    if (reader != nullptr)
    {
        std::unique_ptr<juce::AudioFormatReaderSource> newSource(
            new juce::AudioFormatReaderSource(reader, true));
        transportSource.setSource(newSource.get(), 0, nullptr, reader->sampleRate);
        readerSource.reset(newSource.release());
    }
    estimateBPM(audioURL);
}

void DJAudioPlayer::setGain(double gain)
{
    if (gain >= 0.0 && gain <= 1.0)
        transportSource.setGain(static_cast<float>(gain));
}

void DJAudioPlayer::setSpeed(double ratio)
{
    if (ratio > 0.0 && ratio <= 5.0)
        resampleSource.setResamplingRatio(ratio);
}

void DJAudioPlayer::setPosition(double posInSecs)
{
    transportSource.setPosition(posInSecs);
}

void DJAudioPlayer::setPositionRelative(double pos)
{
    if (pos >= 0.0 && pos <= 1.0)
        setPosition(transportSource.getLengthInSeconds() * pos);
}

void DJAudioPlayer::start()  { transportSource.start(); }
void DJAudioPlayer::stop()   { transportSource.stop();  }

bool DJAudioPlayer::isPlaying() const { return transportSource.isPlaying(); }

double DJAudioPlayer::getPositionRelative() const
{
    double len = transportSource.getLengthInSeconds();
    if (len <= 0.0) return 0.0;
    return transportSource.getCurrentPosition() / len;
}

double DJAudioPlayer::getLengthInSeconds() const
{
    return transportSource.getLengthInSeconds();
}

double DJAudioPlayer::getCurrentPositionInSeconds() const
{
    return transportSource.getCurrentPosition();
}

//==============================================================================
// 3-Band EQ
//==============================================================================
void DJAudioPlayer::setEQLow(float gainDb)
{
    eqLowDb = gainDb;
    updateEQFilters();
}

void DJAudioPlayer::setEQMid(float gainDb)
{
    eqMidDb = gainDb;
    updateEQFilters();
}

void DJAudioPlayer::setEQHigh(float gainDb)
{
    eqHighDb = gainDb;
    updateEQFilters();
}

void DJAudioPlayer::updateEQFilters()
{
    if (currentSampleRate <= 0.0) return;

    // Low shelf at 300 Hz
    auto lowCoef = FilterCoef::makeLowShelf(
        currentSampleRate, 300.0f, 0.707f,
        juce::Decibels::decibelsToGain(eqLowDb));

    // Peak at 1 kHz for mids
    auto midCoef = FilterCoef::makePeakFilter(
        currentSampleRate, 1000.0f, 0.707f,
        juce::Decibels::decibelsToGain(eqMidDb));

    // High shelf at 5 kHz
    auto highCoef = FilterCoef::makeHighShelf(
        currentSampleRate, 5000.0f, 0.707f,
        juce::Decibels::decibelsToGain(eqHighDb));

    // Apply to left chain (index 0=low, 1=mid, 2=high)
    *leftChain.get<0>().coefficients  = *lowCoef;
    *leftChain.get<1>().coefficients  = *midCoef;
    *leftChain.get<2>().coefficients  = *highCoef;

    *rightChain.get<0>().coefficients = *lowCoef;
    *rightChain.get<1>().coefficients = *midCoef;
    *rightChain.get<2>().coefficients = *highCoef;
}

//==============================================================================
// BPM Estimation (R5D) - onset flux based
//==============================================================================
void DJAudioPlayer::estimateBPM(juce::URL audioURL)
{
    estimatedBPM = 0.0f;

    auto* reader = formatManager.createReaderFor(
        audioURL.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)));
    if (reader == nullptr) return;

    std::unique_ptr<juce::AudioFormatReader> r(reader);

    const int analyseSampleRate = 22050;
    const int hopSize           = 512;
    const int windowSize        = 1024;
    const juce::int64 maxSamples = juce::jmin((juce::int64)(analyseSampleRate * 60),
                                               r->lengthInSamples);

    juce::AudioBuffer<float> buf(1, windowSize);
    std::vector<float> onsets;

    float prevEnergy = 0.0f;

    for (juce::int64 pos = 0; pos + windowSize < maxSamples; pos += hopSize)
    {
        // Read with basic downmix to mono
        buf.clear();
        r->read(&buf, 0, windowSize, pos, true, true);

        float energy = 0.0f;
        const float* data = buf.getReadPointer(0);
        for (int i = 0; i < windowSize; ++i)
            energy += data[i] * data[i];
        energy /= static_cast<float>(windowSize);

        float flux = energy - prevEnergy;
        if (flux > 0.0f)
            onsets.push_back(flux);
        else
            onsets.push_back(0.0f);

        prevEnergy = energy;
    }

    // Find strong peaks (top 20%) and measure inter-onset intervals
    if (onsets.empty()) return;

    float maxFlux = *std::max_element(onsets.begin(), onsets.end());
    float threshold = maxFlux * 0.20f;

    std::vector<int> peakIndices;
    for (int i = 1; i + 1 < (int)onsets.size(); ++i)
    {
        if (onsets[i] > threshold &&
            onsets[i] > onsets[i - 1] &&
            onsets[i] >= onsets[i + 1])
        {
            peakIndices.push_back(i);
        }
    }

    if (peakIndices.size() < 2) return;

    // Average inter-onset interval in hops → convert to BPM
    double sumIntervals = 0.0;
    int    count        = 0;
    for (int i = 1; i < (int)peakIndices.size(); ++i)
    {
        int interval = peakIndices[i] - peakIndices[i - 1];
        // Only count intervals that correspond to 50–200 BPM
        double bpmCandidate = 60.0 / (static_cast<double>(interval * hopSize) / analyseSampleRate);
        if (bpmCandidate >= 50.0 && bpmCandidate <= 200.0)
        {
            sumIntervals += bpmCandidate;
            ++count;
        }
    }

    if (count > 0)
        estimatedBPM = static_cast<float>(sumIntervals / count);
}
