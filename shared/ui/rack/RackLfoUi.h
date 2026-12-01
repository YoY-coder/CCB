#pragma once

#include "RackStrip.h"
#include "ui/ShaperScreen.h"
#include "ui/SlotBar.h"

namespace ccb
{

/** Couleur de chaque LFO (anneaux, courbe, main). */
juce::Colour lfoColour (int lfo);

/** Petite "main" d'un LFO : on la glisse sur un potard pour l'affecter.
    Pendant le glisser : la molette regle la plage et la direction, Maj = bipolaire. */
class RackLfoHand : public juce::Component, public juce::SettableTooltipClient
{
public:
    RackLfoHand (int lfo);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    std::function<void (int lfo, const juce::MouseEvent&)> onDragStart, onDragMove, onDragEnd;
    std::function<void (int lfo, float delta)> onWheel;

private:
    int lfo;
    bool dragging = false;
};

/** Un LFO dans la colonne de droite : sa forme en petit (avec la tete de lecture),
    sa main, et une rangee de petits anneaux, un par affectation :
      - glisser verticalement ou molette sur un anneau = plage et direction ;
      - double-clic sur un anneau = supprimer l'affectation.
    Clic sur la forme = deplier l'editeur complet. */
class RackLfoStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    RackLfoStrip (RackUiContext&, int lfo);
    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    std::function<void (int lfo)> onExpand;
    RackLfoHand hand;
    bool expanded = false;

    /** Anneaux d'affectation (index dans la liste du controleur, position). */
    std::vector<std::pair<int, juce::Rectangle<float>>> rings() const;
    juce::Rectangle<float> curveArea() const;

private:
    int ringAt (juce::Point<float>) const;
    juce::String targetName (const juce::String& paramID) const;

    RackUiContext& ctx;
    int lfo;
    juce::Colour colour;
    int dragRing = -1, hoverRing = -1;
    float dragStartAmount = 0.0f, lastY = 0.0f;
};

/** Editeur complet d'un LFO, deplie par-dessus la console : la grille du Shaper
    (dessin, outils, generateur par styles, Chaos / Densite, verrous, annuler),
    ses 8 slots, Smooth et Swing. */
class RackLfoPanel : public juce::Component
{
public:
    RackLfoPanel (RackUiContext&, int lfo);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();
    int getLfo() const noexcept { return lfo; }
    std::function<void()> onClose;

private:
    RackUiContext& ctx;
    int lfo;
    shaper::SlotBar slots;
    shaper::ShaperScreen screen;
    juce::TextButton generate, close { "X" };
    CCBKnob smooth, swing, chaos, density;
};

} // namespace ccb
