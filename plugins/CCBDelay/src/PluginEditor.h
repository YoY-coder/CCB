#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "EchoDisplay.h"
#include "ui/CCBLookAndFeel.h"
#include "ui/CCBComponents.h"
#include "util/Randomizer.h"

/** Interface de CCB Delay.
    Tout est dessine a une taille de base (1000 x 600) dans `content`,
    puis mis a l'echelle d'un bloc : la fenetre garde son ratio et tout
    grandit ou retrecit ensemble.

    Grand ecran (les deux tiers), une rangee de 6 potards, trois icones de mode,
    et un tiroir "..." (ferme par defaut) pour les reglages secondaires. */
class CCBDelayEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CCBDelayEditor (CCBDelayProcessor&);
    ~CCBDelayEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    /** Pour l'outil de capture : ouvre / ferme le tiroir sans animation, fait avancer l'ecran. */
    void setDrawerOpenImmediately (bool open);
    void advanceDisplay (float seconds) { content.display.advance (seconds); timerCallback(); }

private:
    /** Trois petites icones : Stereo / Ping-Pong / Mid-Side. */
    struct ModeIcons : public juce::Component, public juce::SettableTooltipClient
    {
        ModeIcons (juce::AudioProcessorValueTreeState&, juce::Colour accent);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
        juce::String getTooltipFor (int i) const;

        juce::Colour accent;
        int selected = 0, hover = -1;
        std::unique_ptr<juce::ParameterAttachment> attachment;
    };

    /** Bouton "..." du tiroir. */
    struct DrawerButton : public juce::Button
    {
        DrawerButton() : juce::Button ("drawer") {}
        void paintButton (juce::Graphics&, bool over, bool down) override;
    };

    /** Tiroir des reglages secondaires. */
    struct Drawer : public juce::Component
    {
        explicit Drawer (CCBDelayProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;

        CCBDelayProcessor& proc;
        ccb::CCBKnob offset, duck, output;
        ccb::CCBChoice timeChange, pingPongStart;
        ccb::CCBToggle bypass;
        juce::TextButton rnd { "RND" };
        ccb::CCBKnob amount;
        juce::Random rng;
    };

    struct Content : public juce::Component
    {
        explicit Content (CCBDelayProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;
        void layoutDrawer();

        CCBDelayProcessor& proc;
        juce::String footer;

        EchoDisplay display;
        ModeIcons modes;
        DrawerButton drawerButton;
        juce::Component drawerHolder;    // decoupe le tiroir aux bords de l'ecran
        Drawer drawer;
        float drawerPos = 0.0f;          // 0 = ferme, 1 = ouvert (anime)

        ccb::CCBKnob timeMs, timeDiv, feedback, tone, age, width, msFocus, mix;
        juce::Rectangle<float> knobPanel;
    };

    void timerCallback() override;

    CCBDelayProcessor& proc;
    bool ready = false;
    ccb::CCBLookAndFeel lnf;
    Content content;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBDelayEditor)
};
