#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace ccb
{

/** Rangee unique de potards sous l'ecran : 6 au maximum, l'essentiel seulement.
    Les potards gardent tous la meme taille et sont centres dans la rangee ;
    un potard "mis en valeur" (ex. Env Amount) peut etre un peu plus grand. */
class CCBKnobRow : public juce::Component
{
public:
    static constexpr int maxKnobs = 6;

    /** Ajoute un potard (deja relie a son parametre). weight > 1 = plus grand. */
    void add (juce::Component& knob, float weight = 1.0f);

    void resized() override;
    int getNumKnobs() const noexcept { return (int) items.size(); }

private:
    struct Item { juce::Component* comp; float weight; };
    std::vector<Item> items;
};

} // namespace ccb
