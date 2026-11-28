#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include <functional>
#include <vector>

namespace ccb
{

/** Dessine un pictogramme dans une zone, dans une couleur donnee. */
using IconPainter = std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)>;

struct IconSpec
{
    juce::String name;      // petit libelle sous l'icone
    IconPainter paint;
    juce::String tooltip;
};

/** Rangee de petites icones de mode, reliee a un parametre :
      - parametre a choix : une icone par valeur, celle choisie s'allume ;
      - parametre booleen : une seule icone qui s'allume / s'eteint.
    Remplace les menus deroulants. Survol = info-bulle avec le nom. */
class CCBModeIcons : public juce::Component, public juce::TooltipClient
{
public:
    CCBModeIcons (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                  std::vector<IconSpec> icons, juce::Colour accent);

    static constexpr int cellGap = 4, cellHeight = 48;
    int getPreferredWidth() const noexcept;
    /** Largeur d'une icone (50 par defaut ; plus etroit pour de longues rangees). */
    void setCellWidth (int w) { cellWidth = w; repaint(); }

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void enablementChanged() override { setAlpha (isEnabled() ? 1.0f : 0.35f); }
    juce::String getTooltip() override;

    int getSelected() const noexcept { return selected; }
    int getNumIcons() const noexcept { return (int) icons.size(); }
    /** Choisit une icone (comme un clic). Public pour les tests. */
    void choose (int index);
    std::function<void (int)> onChange;

private:
    int cellAt (juce::Point<float>) const;
    juce::Rectangle<float> cell (int i) const;

    std::vector<IconSpec> icons;
    juce::Colour accent;
    bool isToggle = false;
    int selected = 0, hover = -1;
    int cellWidth = 50;
    std::unique_ptr<juce::ParameterAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBModeIcons)
};

} // namespace ccb
