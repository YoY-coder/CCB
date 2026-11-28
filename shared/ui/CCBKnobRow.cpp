#include "CCBKnobRow.h"

namespace ccb
{

void CCBKnobRow::add (juce::Component& knob, float weight)
{
    jassert ((int) items.size() < maxKnobs);   // la philosophie CCB : 6 potards maximum en facade
    if ((int) items.size() >= maxKnobs) return;
    items.push_back ({ &knob, juce::jlimit (0.5f, 2.0f, weight) });
    addAndMakeVisible (knob);
    resized();
}

void CCBKnobRow::resized()
{
    if (items.empty()) return;
    // Largeur d'un emplacement standard : comme s'il y avait toujours 6 potards,
    // pour que les potards aient la meme taille d'un plugin a l'autre.
    const float slot = (float) getWidth() / (float) maxKnobs;
    float total = 0.0f;
    for (auto& it : items) total += slot * it.weight;
    float x = ((float) getWidth() - total) * 0.5f;
    for (auto& it : items)
    {
        const float w = slot * it.weight;
        const float h = juce::jmin ((float) getHeight(), (float) getHeight() * (0.86f + 0.14f * (it.weight - 1.0f)));
        it.comp->setBounds (juce::Rectangle<float> (x, ((float) getHeight() - h) * 0.5f, w, h).reduced (6.0f, 0.0f).toNearestInt());
        x += w;
    }
}

} // namespace ccb
