/*
  ==============================================================================
    EQComponent.cpp
  ==============================================================================
*/

#include "EQComponent.h"

EQComponent::EQComponent(DJAudioPlayer* _player, const juce::String& _deckId)
    : player(_player), deckId(_deckId)
{
    auto setupKnob = [this](juce::Slider& s, juce::Label& l, const juce::String& name)
    {
        s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
        s.setRange(-24.0, 24.0, 0.1);
        s.setValue(0.0, juce::dontSendNotification);
        s.addListener(this);
        addAndMakeVisible(s);

        l.setText(name, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::Font(11.0f, juce::Font::bold));
        addAndMakeVisible(l);
    };

    setupKnob(lowKnob,  lowLabel,  "LOW");
    setupKnob(midKnob,  midLabel,  "MID");
    setupKnob(highKnob, highLabel, "HIGH");

    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setFont(juce::Font(13.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colours::orange);
    addAndMakeVisible(titleLabel);
}

EQComponent::~EQComponent() {}

void EQComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1a1a2e));
    g.setColour(juce::Colours::orange.withAlpha(0.6f));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 6, 1.5f);
}

void EQComponent::resized()
{
    auto area = getLocalBounds().reduced(4);
    titleLabel.setBounds(area.removeFromTop(20));

    int knobW = area.getWidth() / 3;
    int labelH = 16;

    auto lowArea  = area.removeFromLeft(knobW);
    auto midArea  = area.removeFromLeft(knobW);
    auto highArea = area;

    lowLabel .setBounds(lowArea .removeFromBottom(labelH));
    midLabel .setBounds(midArea .removeFromBottom(labelH));
    highLabel.setBounds(highArea.removeFromBottom(labelH));

    lowKnob .setBounds(lowArea);
    midKnob .setBounds(midArea);
    highKnob.setBounds(highArea);
}

void EQComponent::sliderValueChanged(juce::Slider* slider)
{
    if (slider == &lowKnob)
        player->setEQLow(static_cast<float>(lowKnob.getValue()));
    else if (slider == &midKnob)
        player->setEQMid(static_cast<float>(midKnob.getValue()));
    else if (slider == &highKnob)
        player->setEQHigh(static_cast<float>(highKnob.getValue()));
}

void EQComponent::loadState(const juce::XmlElement* xml)
{
    if (xml == nullptr) return;

    float low  = static_cast<float>(xml->getDoubleAttribute("low",  0.0));
    float mid  = static_cast<float>(xml->getDoubleAttribute("mid",  0.0));
    float high = static_cast<float>(xml->getDoubleAttribute("high", 0.0));

    lowKnob .setValue(low,  juce::dontSendNotification);
    midKnob .setValue(mid,  juce::dontSendNotification);
    highKnob.setValue(high, juce::dontSendNotification);

    player->setEQLow(low);
    player->setEQMid(mid);
    player->setEQHigh(high);
}

std::unique_ptr<juce::XmlElement> EQComponent::saveState() const
{
    auto xml = std::make_unique<juce::XmlElement>("EQ");
    xml->setAttribute("deckId", deckId);
    xml->setAttribute("low",    lowKnob .getValue());
    xml->setAttribute("mid",    midKnob .getValue());
    xml->setAttribute("high",   highKnob.getValue());
    return xml;
}
