/*
  ==============================================================================
    MainComponent.cpp
  ==============================================================================
*/

#include "MainComponent.h"

MainComponent::MainComponent()
{
    setSize(1100, 700);

    if (juce::RuntimePermissions::isRequired(juce::RuntimePermissions::recordAudio)
        && !juce::RuntimePermissions::isGranted(juce::RuntimePermissions::recordAudio))
    {
        juce::RuntimePermissions::request(juce::RuntimePermissions::recordAudio,
            [&](bool granted) { if (granted) setAudioChannels(0, 2); });
    }
    else
    {
        setAudioChannels(0, 2);
    }

    addAndMakeVisible(deckGUI1);
    addAndMakeVisible(deckGUI2);
    addAndMakeVisible(playlistComponent);

    formatManager.registerBasicFormats();

    loadEQState();
}

MainComponent::~MainComponent()
{
    saveEQState();
    shutdownAudio();
}

//==============================================================================
void MainComponent::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    player1.prepareToPlay(samplesPerBlockExpected, sampleRate);
    player2.prepareToPlay(samplesPerBlockExpected, sampleRate);

    mixerSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
    mixerSource.addInputSource(&player1, false);
    mixerSource.addInputSource(&player2, false);
}

void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    mixerSource.getNextAudioBlock(bufferToFill);
}

void MainComponent::releaseResources()
{
    player1.releaseResources();
    player2.releaseResources();
    mixerSource.releaseResources();
}

//==============================================================================
void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff060612));

    // Header bar
    g.setColour(juce::Colour(0xff1a1a3a));
    g.fillRect(0, 0, getWidth(), 30);
    g.setColour(juce::Colours::orange);
    g.setFont(juce::Font(16.0f, juce::Font::bold));
    g.drawText("OtoDecks  |  DJ Mixing Application",
               0, 0, getWidth(), 30, juce::Justification::centred);
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop(30); // header

    // Bottom third = playlist
    auto playlistArea = area.removeFromBottom(area.getHeight() / 3);
    playlistComponent.setBounds(playlistArea);

    // Top two-thirds = two decks side by side
    int halfW = area.getWidth() / 2;
    deckGUI1.setBounds(area.removeFromLeft(halfW));
    deckGUI2.setBounds(area);
}

//==============================================================================
// EQ Persistence (R4B)
//==============================================================================
juce::File MainComponent::getEQFile() const
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
               .getChildFile("OtoDecks_EQ.xml");
}

void MainComponent::saveEQState()
{
    juce::XmlElement root("EQState");

    // Access EQ components via DeckGUI public method
    // We read values directly from the players
    auto* d1 = root.createNewChildElement("EQ");
    d1->setAttribute("deckId", "deck1");
    d1->setAttribute("low",    player1.getEQLow());
    d1->setAttribute("mid",    player1.getEQMid());
    d1->setAttribute("high",   player1.getEQHigh());

    auto* d2 = root.createNewChildElement("EQ");
    d2->setAttribute("deckId", "deck2");
    d2->setAttribute("low",    player2.getEQLow());
    d2->setAttribute("mid",    player2.getEQMid());
    d2->setAttribute("high",   player2.getEQHigh());

    root.writeTo(getEQFile());
}

void MainComponent::loadEQState()
{
    auto file = getEQFile();
    if (!file.exists()) return;

    auto xml = juce::XmlDocument::parse(file);
    if (xml == nullptr) return;

    for (auto* child : xml->getChildIterator())
    {
        juce::String id = child->getStringAttribute("deckId");
        float low  = static_cast<float>(child->getDoubleAttribute("low",  0.0));
        float mid  = static_cast<float>(child->getDoubleAttribute("mid",  0.0));
        float high = static_cast<float>(child->getDoubleAttribute("high", 0.0));

        if (id == "deck1")
        {
            player1.setEQLow(low);
            player1.setEQMid(mid);
            player1.setEQHigh(high);
        }
        else if (id == "deck2")
        {
            player2.setEQLow(low);
            player2.setEQMid(mid);
            player2.setEQHigh(high);
        }
    }
}
