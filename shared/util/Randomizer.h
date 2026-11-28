#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace ccb
{

/** Randomisation reutilisable par toutes les briques CCB et par CCB Rack.

    Chaque brique declare, pour les parametres qu'elle accepte de voir tires
    au sort, une plage "musicale" (en unites reelles du parametre : %, Hz,
    index de choix...). Les parametres absents (output, bypass, oversampling...)
    ne sont jamais touches.

    Amount (0..1) :
      - parametre continu : la nouvelle valeur part de la valeur actuelle et va
        vers une cible tiree dans la plage, d'autant plus loin que Amount est grand.
        A 10 % : petite variation autour du reglage. A 100 % : tirage complet.
      - parametre a choix (vitesse...) : change avec une probabilite egale a Amount.

    Le lissage des valeurs est fait par la brique DSP (SmoothedValue) :
    le changement ne produit pas de clic sur les reglages continus.
    A appeler depuis le fil de l'interface (message thread).
*/
class Randomizer
{
public:
    struct Range
    {
        juce::String paramID;
        float min = 0.0f, max = 1.0f;
        bool fullRangeAtMaxAmount = false;
    };

    /** fullRangeAtMaxAmount : a Amount = 100 %, la plage s'ouvre a toute la course
        du parametre (ex. drive a fond permis seulement a 100 %). Desactive par defaut. */
    void add (const juce::String& paramID, float min, float max, bool fullRangeAtMaxAmount = false)
    {
        ranges.push_back ({ paramID, juce::jmin (min, max), juce::jmax (min, max), fullRangeAtMaxAmount });
    }

    const std::vector<Range>& getRanges() const noexcept { return ranges; }

    /** Calcule une nouvelle valeur (en unites reelles). Fonction pure, testable. */
    static float pick (float current, float lo, float hi, float amount, bool discrete, juce::Random& rng)
    {
        amount = juce::jlimit (0.0f, 1.0f, amount);
        if (discrete)
        {
            if (rng.nextFloat() >= amount)
                return current;
            const int a = juce::roundToInt (lo), b = juce::roundToInt (hi);
            return (float) (a + rng.nextInt (b - a + 1));
        }
        const float target = lo + rng.nextFloat() * (hi - lo);
        return current + (target - current) * amount;
    }

    /** Tire de nouvelles valeurs et les envoie a l'hote (automation comprise). */
    void randomize (juce::AudioProcessorValueTreeState& state, float amount, juce::Random& rng) const
    {
        for (const auto& r : ranges)
        {
            auto* p = state.getParameter (r.paramID);
            if (p == nullptr)
                continue;

            const auto& range = p->getNormalisableRange();
            const float current = p->convertFrom0to1 (p->getValue());
            const bool discrete = p->isDiscrete() || p->isBoolean();
            const bool open = r.fullRangeAtMaxAmount && amount >= 0.999f;
            float v = pick (current, open ? range.start : r.min, open ? range.end : r.max, amount, discrete, rng);
            v = juce::jlimit (range.start, range.end, v);

            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (v));
            p->endChangeGesture();
        }
    }

private:
    std::vector<Range> ranges;
};

} // namespace ccb
