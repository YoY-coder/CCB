#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include <functional>
#include <vector>

namespace ccb
{

/** Tiroir "⋯" repliable, ferme par defaut.

    Il glisse depuis la droite par-dessus l'ecran et contient tout ce qui
    n'est pas essentiel : potards secondaires (grille de 3), selecteurs et
    interrupteurs (pleine largeur), puis, toujours en bas : Output, Bypass,
    RND + Amount. */
class CCBDrawer : public juce::Component, private juce::Timer
{
public:
    explicit CCBDrawer (juce::Colour accent);
    ~CCBDrawer() override;

    /** Titre de groupe (petites majuscules). */
    void addSection (const juce::String& title);
    /** Potard (grille de 3 par ligne). */
    void addKnob (juce::Component& knob);
    /** Element pleine largeur (selecteur, interrupteur...). */
    void addWide (juce::Component& comp, int height = 50);
    /** Deux elements cote a cote (ex. deux interrupteurs). */
    void addPair (juce::Component& left, juce::Component& right, int height = 30);
    /** Pied commun a tous les plugins : Output, Bypass, RND + Amount. */
    void setFooter (juce::Component& output, juce::Component& bypass, juce::Component& rnd, juce::Component& amount);

    /** Zone occupee quand le tiroir est ouvert (dans le parent). */
    void setOpenBounds (juce::Rectangle<int> r);
    void setOpen (bool shouldBeOpen, bool animate = true);
    bool isOpen() const noexcept { return open; }
    std::function<void (bool)> onOpenChanged;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int headerHeight = 40;

private:
    void timerCallback() override;
    void applyPosition();

    struct Row
    {
        enum class Kind { section, knobs, wide, pair } kind;
        juce::String title;
        std::vector<juce::Component*> comps;
        int height = 0;
    };

    juce::Colour accent;
    std::vector<Row> rows;
    juce::Component *output = nullptr, *bypass = nullptr, *rnd = nullptr, *amount = nullptr;
    juce::TextButton closeButton;
    juce::Rectangle<int> openBounds;
    bool open = false;
    float t = 0.0f;    // 0 ferme, 1 ouvert

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBDrawer)
};

} // namespace ccb
