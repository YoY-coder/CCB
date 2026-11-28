#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/CCBLookAndFeel.h"
#include "ui/CCBComponents.h"
#include "ui/CCBNoiseScope.h"
#include "ui/CCBNoiseIcon.h"
#include "util/Randomizer.h"

/** Interface de CCB Noise.
    Tout est dessine a une taille de base (1120 x 720) dans `content`,
    puis mis a l'echelle d'un bloc : la fenetre garde son ratio et tout
    grandit ou retrecit ensemble. */
class CCBNoiseEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CCBNoiseEditor (CCBNoiseProcessor&);
    ~CCBNoiseEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    /** Carte d'un slot de bruit (A ou B). */
    struct SlotCard : public juce::Component
    {
        SlotCard (CCBNoiseProcessor&, int slotIndex);
        void paint (juce::Graphics&) override;
        void resized() override;

        int index;
        ccb::CCBToggle on;
        ccb::CCBSelector type;
        ccb::CCBNoiseIcon icon;
        ccb::CCBToggle envFollow;
        ccb::CCBKnob level, texture, age, hp, lp, width;
    };

    struct Content : public juce::Component
    {
        explicit Content (CCBNoiseProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;

        CCBNoiseProcessor& proc;
        juce::String footer;

        ccb::CCBNoiseScope scope;
        SlotCard slotA, slotB;

        ccb::CCBChoice detectSource;
        ccb::CCBKnob detectHpf, attack, release, sensitivity, threshold, floor, envAmount, envToTone;

        ccb::CCBKnob mix, dry, output;
        ccb::CCBChoice humFreq;
        ccb::CCBToggle noiseOnly, bypass, stopWithTransport;
        juce::TextButton rnd { "RND" };
        ccb::CCBKnob amount;

        juce::Rectangle<float> followPanel, outPanel;

        ccb::Randomizer randomizer;
        juce::Random rng;
    };

    void timerCallback() override;

    CCBNoiseProcessor& proc;
    bool ready = false;
    ccb::CCBLookAndFeel lnf;
    Content content;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBNoiseEditor)
};
