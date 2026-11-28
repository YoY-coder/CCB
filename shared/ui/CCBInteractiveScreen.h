#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include <vector>

namespace ccb
{

/** Base des grands ecrans centraux de la suite CCB.

    Un ecran est a la fois un AFFICHAGE qui vit avec le son et un CONTROLE :
    on y relie des parametres a des gestes de souris (glisser horizontal,
    vertical, avec ou sans Alt). Comportement commun :
      - Shift + glisser : reglage fin (8x plus precis) ;
      - double-clic : les parametres du geste reviennent a leur defaut ;
      - survol : les valeurs reglables s'affichent en bas de l'ecran.
    L'animation tourne a cadence fixe (30 ou 60 images/s) et s'arrete
    quand l'ecran n'est pas visible.

    Les classes derivees dessinent leur contenu dans paintContent() et
    font evoluer leurs animations dans tick(). Elles peuvent aussi
    intercepter un clic (hitTestControl) pour des poignees particulieres
    (noeuds de filtre, point de seuil...). */
class CCBInteractiveScreen : public juce::Component,
                             public juce::SettableTooltipClient,
                             private juce::Timer
{
public:
    enum class Axis { horizontal, vertical };

    CCBInteractiveScreen (juce::AudioProcessorValueTreeState& state, juce::Colour accent, int framesPerSecond = 30);
    ~CCBInteractiveScreen() override;

    /** Relie un geste a un parametre. `alt` : le geste ne s'applique qu'avec Alt.
        `pixelsForFullRange` : distance a parcourir (a la taille de base) pour
        balayer toute la course. */
    void bindDrag (const juce::String& paramID, Axis axis, bool alt = false, float pixelsForFullRange = 360.0f,
                   const juce::String& displayName = {});

    void paint (juce::Graphics&) final;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void modifierKeysChanged (const juce::ModifierKeys&) override { repaint(); }
    void visibilityChanged() override;

    /** Fait avancer l'animation (appele par le minuteur ; public pour les captures). */
    void advance (float seconds);

    /** Fond d'ecran commun (verre sombre, lueur, grain) et lignes de balayage. */
    static void paintScreenBackground (juce::Graphics&, juce::Rectangle<float>, juce::Colour accent);
    static void paintScanlines (juce::Graphics&, juce::Rectangle<float>);

    /** Valeur d'un parametre, en texte avec unite. */
    juce::String valueText (const juce::String& paramID) const;

    /** Zone ou les gestes "glisser" s'appliquent (par defaut : tout l'ecran). */
    virtual juce::Rectangle<float> dragArea() const { return getLocalBounds().toFloat(); }

protected:
    virtual void paintContent (juce::Graphics&) = 0;
    virtual void tick (float /*seconds*/) {}
    /** Retourne true si la classe derivee prend ce clic en charge (poignee...). */
    virtual bool controlMouseDown (const juce::MouseEvent&) { return false; }
    virtual void controlMouseDrag (const juce::MouseEvent&) {}
    virtual void controlMouseUp (const juce::MouseEvent&) {}
    virtual bool controlDoubleClick (const juce::MouseEvent&) { return false; }
    /** Texte d'aide montre au survol (en plus des valeurs). */
    virtual juce::String hintText() const;

    juce::AudioProcessorValueTreeState& state;
    juce::Colour accent;
    bool hovering = false, dragging = false;

    /** Deplacement de souris converti en "pas fins" quand Shift est enfonce. */
    juce::Point<float> fineDelta (const juce::MouseEvent& e);

    /** Ecrit une valeur normalisee 0..1 dans un parametre (pendant un geste deja commence). */
    void setNormalised (const juce::String& paramID, float v);
    void beginGesture (const juce::String& paramID);
    void endGesture (const juce::String& paramID);

private:
    void timerCallback() override;

    struct Binding
    {
        juce::RangedAudioParameter* param;
        Axis axis;
        bool alt;
        float pixels;
        juce::String name;
        float start = 0.0f;
        bool active = false;
    };
    std::vector<Binding> bindings;
    bool controlCaptured = false;
    juce::Point<float> lastReal, accumulated;
    int fps;
    double lastTime = 0.0;
};

} // namespace ccb
