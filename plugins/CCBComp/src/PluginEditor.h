#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/CCBLookAndFeel.h"
#include "ui/CCBComponents.h"
#include "ui/CCBVuMeter.h"
#include "util/Randomizer.h"

/** Boutons de ratio du modele FET (4 / 8 / 12 / 20), comme sur la face avant
    d'un 1176. Ils ecrivent dans comp_ratio ; avec All Buttons, tous s'allument. */
class FetRatioButtons : public juce::Component
{
public:
    FetRatioButtons (juce::AudioProcessorValueTreeState& state, juce::Colour accent);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void refresh();

    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> ratioAtt, abmAtt;
    float ratio = 4.0f;
    bool abm = false;
};

/** Interface de CCB Comp.
    Tout est dessine a une taille de base (1100 x 700) dans `content`,
    puis mis a l'echelle d'un bloc : la fenetre garde son ratio. */
class CCBCompEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CCBCompEditor (CCBCompProcessor&);
    ~CCBCompEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    /** Pour les captures automatiques : fait avancer les vu-metres sans boucle de messages. */
    void advanceMeters (float seconds, int historyPoints);

private:
    struct Content : public juce::Component
    {
        explicit Content (CCBCompProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;
        void updateForMode (int mode);

        CCBCompProcessor& proc;
        juce::String footer;
        int mode = 1;

        ccb::CCBChoice model;
        ccb::CCBChoice meterSource;
        ccb::CCBVuMeter vu;
        ccb::CCBGrHistory history;

        ccb::CCBKnob threshold, ratio, attack, release, knee, detect;
        FetRatioButtons fetRatio;
        ccb::CCBToggle autoRelease, allButtons;

        ccb::CCBKnob scHpf, link;

        ccb::CCBKnob color, makeup, mix, output;
        ccb::CCBToggle autoMakeup, bypass;
        juce::TextButton rnd { "RND" };
        ccb::CCBKnob amount;

        juce::Rectangle<float> modelPanel, dynPanel, scPanel, outPanel;
        std::unique_ptr<juce::ParameterAttachment> modeAtt;

        ccb::Randomizer randomizer;
        juce::Random rng;
    };

    void timerCallback() override;

    CCBCompProcessor& proc;
    bool ready = false;
    ccb::CCBLookAndFeel lnf;
    Content content;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBCompEditor)
};
