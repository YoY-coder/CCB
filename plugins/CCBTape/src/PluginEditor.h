#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/CCBLookAndFeel.h"
#include "ui/CCBComponents.h"
#include "ui/CCBTapeReels.h"
#include "util/Randomizer.h"

/** Interface de CCB Tape.
    Tout est dessine a une taille de base (1000 x 600) dans `content`,
    puis mis a l'echelle d'un bloc : la fenetre garde son ratio et tout
    grandit ou retrecit ensemble. */
class CCBTapeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CCBTapeEditor (CCBTapeProcessor&);
    ~CCBTapeEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    struct Content : public juce::Component
    {
        explicit Content (CCBTapeProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;

        CCBTapeProcessor& proc;
        juce::String footer;

        ccb::CCBTapeReels reels;

        ccb::CCBKnob drive, tone;
        ccb::CCBChoice speed;
        ccb::CCBToggle autoGain;

        ccb::CCBKnob wow, flutter, wowRate, drift;

        ccb::CCBKnob hiss, mix, output;
        ccb::CCBChoice oversampling;
        ccb::CCBToggle bypass;
        juce::TextButton rnd { "RND" };
        ccb::CCBKnob amount;

        juce::Rectangle<float> satPanel, modPanel, outPanel;

        ccb::Randomizer randomizer;
        juce::Random rng;
    };

    void timerCallback() override;

    CCBTapeProcessor& proc;
    bool ready = false;
    ccb::CCBLookAndFeel lnf;
    Content content;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBTapeEditor)
};
