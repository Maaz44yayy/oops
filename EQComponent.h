/*
  ==============================================================================
    EQComponent.h
    A panel with three rotary knobs controlling low, mid, and high EQ bands
    for a DJAudioPlayer. Persists settings via XML.
  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DJAudioPlayer.h"

class EQComponent : public juce::Component,
                    public juce::Slider::Listener
{
public:
    /**
     * Constructor.
     * @param player  The DJAudioPlayer this EQ is connected to.
     * @param deckId  A unique string identifier (e.g. "deck1") used for persistence.
     */
    EQComponent(DJAudioPlayer* player, const juce::String& deckId);
    ~EQComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /** Slider::Listener callback. */
    void sliderValueChanged(juce::Slider* slider) override;

    /**
     * Load EQ settings from an XmlElement.
     * @param xml  The element to read from (may be nullptr).
     */
    void loadState(const juce::XmlElement* xml);

    /**
     * Save current EQ settings into a new XmlElement.
     * @return  Caller owns the returned XmlElement.
     */
    std::unique_ptr<juce::XmlElement> saveState() const;

    /** Returns the deck identifier string. */
    const juce::String& getDeckId() const { return deckId; }

private:
    DJAudioPlayer* player;
    juce::String   deckId;

    juce::Slider lowKnob;
    juce::Slider midKnob;
    juce::Slider highKnob;

    juce::Label lowLabel  { {}, "LOW"  };
    juce::Label midLabel  { {}, "MID"  };
    juce::Label highLabel { {}, "HIGH" };
    juce::Label titleLabel{ {}, "EQ"   };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EQComponent)
};
