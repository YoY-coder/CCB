#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace ccb
{

/** Ecran dont les points graphiques (noeuds du filtre, point du pad Crush, poignees des
    ecrans du rack) peuvent recevoir un LFO : la vue du rack y trace une "trajectoire".

    Chaque point pilote au plus deux parametres (X et Y). Les valeurs echangees sont
    normalisees (0..1, comme RangedAudioParameter::getValue). Positions en coordonnees
    locales du composant. */
struct ModPointSource
{
    virtual ~ModPointSource() = default;

    virtual int getNumModPoints() const = 0;
    /** Parametre de l'axe (0 = X, 1 = Y) ; nullptr si le point ne bouge pas sur cet axe. */
    virtual juce::RangedAudioParameter* modPointParam (int point, int axis) const = 0;
    /** Ou serait le point pour ces valeurs normalisees de ses parametres X et Y. */
    virtual juce::Point<float> modPointPosition (int point, float normX, float normY) const = 0;
    /** Valeurs normalisees (X, Y) qui placeraient le point a cette position. */
    virtual juce::Point<float> modPointValues (int point, juce::Point<float> pos) const = 0;
    virtual bool modPointEnabled (int) const { return true; }
    virtual juce::String modPointName (int) const { return {}; }

    /** Valeur normalisee actuelle (0.5 si pas de parametre). */
    float modPointBase (int point, int axis) const
    {
        auto* p = modPointParam (point, axis);
        return p != nullptr ? p->getValue() : 0.5f;
    }
    juce::Point<float> modPointBasePosition (int point) const
    {
        return modPointPosition (point, modPointBase (point, 0), modPointBase (point, 1));
    }
};

} // namespace ccb
