#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/CCBLookAndFeel.h"
#include "ui/CCBComponents.h"
#include "ui/CCBFilterDisplay.h"
#include "util/Randomizer.h"

/** Interface de CCB Filter.
    Tout est dessine a une taille de base (1100 x 720) dans `content`, puis mis
    a l'echelle d'un bloc : la fenetre garde son ratio et tout grandit ensemble. */
class CCBFilterEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CCBFilterEditor (CCBFilterProcessor&);
    ~CCBFilterEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    struct Content : public juce::Component
    {
        explicit Content (CCBFilterProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;

        CCBFilterProcessor& proc;
        juce::String footer;

        ccb::CCBFilterDisplay display;

        ccb::CCBToggle hpOn;
        ccb::CCBKnob hpFreq, hpRes, hpSlope;
        ccb::CCBToggle lpOn;
        ccb::CCBKnob lpFreq, lpRes, lpSlope;

        ccb::CCBChoice mode;
        ccb::CCBKnob drive, resComp, drift, spread;

        ccb::CCBToggle autoGain;
        ccb::CCBKnob mix, output;
        ccb::CCBChoice oversampling;
        ccb::CCBToggle bypass, analyzer;
        juce::TextButton rnd { "RND" };
        ccb::CCBKnob amount;

        juce::Rectangle<float> hpPanel, lpPanel, charPanel, outPanel;

        ccb::Randomizer randomizer;
        juce::Random rng;
    };

    void timerCallback() override;

    CCBFilterProcessor& proc;
    bool ready = false;
    ccb::CCBLookAndFeel lnf;
    Content content;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBFilterEditor)
};
