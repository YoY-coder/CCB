#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include "CCBComponents.h"
#include "CCBDrawer.h"
#include "CCBKnobRow.h"
#include "util/Randomizer.h"
#include <functional>

namespace ccb
{

/** Gabarit commun a tous les modules CCB (et futurs panneaux de CCB Rack).

      +--------------------------------------------------------------+
      | CCB // NOM   sous-titre      [icones de mode]        [ ⋯ ]  |  en-tete
      | +----------------------------------------------------------+ |
      | |                                                    [RND] | |
      | |            grand ecran central interactif                | |  ~2/3
      | |                                                          | |
      | +----------------------------------------------------------+ |
      |      ( )     ( )     ( )     ( )     ( )     ( )             |  6 potards max
      | pied : latence, frequence...                                 |
      +--------------------------------------------------------------+
    Le tiroir "⋯" glisse par-dessus la droite de l'ecran.

    Tout est place a une taille de base fixe (baseWidth x baseHeight) ;
    l'editeur du plugin (ou le Rack) met le panneau a l'echelle d'un bloc. */
class CCBModuleLayout : public juce::Component, private juce::Timer
{
public:
    static constexpr int baseWidth = 1000, baseHeight = 660;
    static constexpr int headerHeight = 58;

    CCBModuleLayout (juce::AudioProcessorValueTreeState& state, const juce::String& name, const juce::String& subtitle,
                     juce::Colour accent, const juce::String& rndAmountID);
    ~CCBModuleLayout() override;

    /** Icones de mode au centre de l'en-tete (plusieurs groupes possibles). */
    void addHeaderItem (juce::Component& c, int width);
    /** Le grand ecran central. */
    void setScreen (juce::Component& screen);
    /** Element place PAR-DESSUS l'ecran (valeurs neon...), position relative a l'ecran. */
    void addScreenOverlay (juce::Component& c, juce::Rectangle<int> boundsInScreen);
    /** Change la position d'un element deja pose sur l'ecran. */
    void moveScreenOverlay (juce::Component& c, juce::Rectangle<int> boundsInScreen);

    /** Les plages RND du module (le Randomizer est fourni par le module DSP). */
    Randomizer& getRandomizer() noexcept { return randomizer; }
    /** Tire au sort (bouton RND du tiroir ou du coin de l'ecran). */
    void randomize();

    /** Pied de page (latence...), relu 4 fois par seconde. */
    std::function<juce::String()> footerText;

    CCBKnobRow knobRow;
    CCBDrawer drawer;

    /** Bouton "⋯" de l'en-tete et petit RND du coin de l'ecran. */
    juce::TextButton drawerButton, cornerRnd { "RND" };

    /** Elements standard du pied du tiroir, crees ici pour tous les modules. */
    void setStandardDrawerFooter (const juce::String& outputID, const juce::String& bypassID);

    juce::Rectangle<int> getScreenBounds() const noexcept { return screenBounds; }
    juce::Colour getAccent() const noexcept { return accent; }
    juce::AudioProcessorValueTreeState& getState() noexcept { return state; }

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

protected:
    juce::AudioProcessorValueTreeState& state;

private:
    void timerCallback() override;

    juce::String name, subtitle, footer;
    juce::Colour accent;
    juce::String rndAmountID;
    Randomizer randomizer;
    juce::Random rng;

    struct HeaderItem { juce::Component* comp; int width; };
    std::vector<HeaderItem> headerItems;
    juce::Component* screen = nullptr;
    struct Overlay { juce::Component* comp; juce::Rectangle<int> rel; };
    std::vector<Overlay> overlays;
    juce::Rectangle<int> screenBounds;

    std::unique_ptr<CCBKnob> outputKnob, amountKnob;
    std::unique_ptr<CCBToggle> bypassToggle;
    juce::TextButton drawerRnd { "RND" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBModuleLayout)
};

} // namespace ccb
