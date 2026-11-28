#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "TransferCurveDisplay.h"
#include "ui/CCBLookAndFeel.h"
#include "ui/CCBComponents.h"
#include "util/Randomizer.h"

/** Interface de CCB Distortion : Entree, Saturation (ecran de courbe), Sortie.
    Tout est dessine a une taille de base (1000 x 600) dans `content`,
    puis mis a l'echelle d'un bloc (meme principe que CCB Tape). */
class CCBDistortionEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CCBDistortionEditor (CCBDistortionProcessor&);
    ~CCBDistortionEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    struct Content : public juce::Component
    {
        explicit Content (CCBDistortionProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;

        CCBDistortionProcessor& proc;
        juce::String footer;

        // Entree
        ccb::CCBKnob drive, tight, bias;
        // Saturation
        ccb::CCBChoice mode;
        TransferCurveDisplay curve;
        ccb::CCBKnob character;
        // Sortie
        ccb::CCBKnob downsample, tone, lowpass, mix, output;
        ccb::CCBToggle autoGain, bypass;
        ccb::CCBChoice oversampling;
        juce::TextButton rnd { "RND" };
        ccb::CCBKnob amount;

        juce::Rectangle<float> inPanel, satPanel, outPanel;

        ccb::Randomizer randomizer;
        juce::Random rng;
    };

    void timerCallback() override;

    CCBDistortionProcessor& proc;
    bool ready = false;
    ccb::CCBLookAndFeel lnf;
    Content content;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBDistortionEditor)
};
