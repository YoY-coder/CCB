#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/CCBLookAndFeel.h"
#include "ui/CCBComponents.h"
#include "ui/CCBCrushPad.h"
#include "util/Randomizer.h"

/** Interface de CCB Crush : graphique et simple.
    Un grand pad XY (Bits / Rate) avec oscilloscope, trois icones de mode,
    une rangee de cinq potards, et un tiroir "..." pour le reste.
    Tout est dessine a une taille de base (1040 x 760) dans `content`,
    puis mis a l'echelle d'un bloc : la fenetre garde son ratio. */
class CCBCrushEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CCBCrushEditor (CCBCrushProcessor&);
    ~CCBCrushEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    /** Pour les captures : ouvre / ferme le tiroir et rafraichit le pad. */
    void setDrawerOpen (bool shouldBeOpen) { content.setDrawer (shouldBeOpen); }
    void refreshPad() { content.pad.refreshNow(); timerCallback(); }

private:
    struct Drawer : public juce::Component
    {
        explicit Drawer (CCBCrushProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override {}   // ne laisse pas passer les clics vers le pad

        CCBCrushProcessor& proc;
        ccb::CCBKnob spread, gate, output;
        ccb::CCBToggle dither, bypass;
        juce::TextButton rnd { "RND" };
        ccb::CCBKnob amount;
    };

    struct Content : public juce::Component
    {
        explicit Content (CCBCrushProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;
        void setDrawer (bool open);
        void randomize();

        CCBCrushProcessor& proc;
        juce::String footer, effectiveText;

        ccb::CCBCrushModeSelector modes;
        juce::TextButton drawerButton;
        ccb::CCBCrushPad pad;
        juce::TextButton padRnd { "RND" };
        ccb::CCBNeonValue bitsValue, rateValue;
        ccb::CCBKnob drive, alias, jitter, wander, mix;
        Drawer drawer;

        ccb::Randomizer randomizer;
        juce::Random rng;
    };

    void timerCallback() override;

    CCBCrushProcessor& proc;
    bool ready = false;
    ccb::CCBLookAndFeel lnf;
    Content content;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBCrushEditor)
};
