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
        float minAmount = 0.0f;   // en dessous de cet Amount, le parametre n'est pas touche
        // Plage elargie, utilisee a la place de [min, max] quand Amount >= wideFromAmount
        // (ex. feedback 15-75 %, jusqu'a 100 % seulement pour les grands tirages).
        float wideFromAmount = 2.0f, wideMin = 0.0f, wideMax = 1.0f;
    };

    /** fullRangeAtMaxAmount : a Amount = 100 %, la plage s'ouvre a toute la course
        du parametre (ex. drive a fond permis seulement a 100 %). Desactive par defaut. */
    void add (const juce::String& paramID, float min, float max, bool fullRangeAtMaxAmount = false)
    {
        Range r;
        r.paramID = paramID; r.min = juce::jmin (min, max); r.max = juce::jmax (min, max);
        r.fullRangeAtMaxAmount = fullRangeAtMaxAmount;
        ranges.push_back (r);
    }

    /** minAmount (0..1) : le parametre n'est tire au sort que si Amount >= minAmount
        (ex. un mode extreme reserve aux grands tirages). */
    void add (const juce::String& paramID, float min, float max, float minAmount)
    {
        Range r;
        r.paramID = paramID; r.min = juce::jmin (min, max); r.max = juce::jmax (min, max);
        r.minAmount = minAmount;
        ranges.push_back (r);
    }

    /** Plage [min, max] en temps normal, elargie a [wideMin, wideMax] quand
        Amount >= wideFromAmount. */
    void addWidening (const juce::String& paramID, float min, float max,
                      float wideFromAmount, float wideMin, float wideMax)
    {
        Range r;
        r.paramID = paramID; r.min = juce::jmin (min, max); r.max = juce::jmax (min, max);
        r.wideFromAmount = wideFromAmount;
        r.wideMin = juce::jmin (wideMin, wideMax); r.wideMax = juce::jmax (wideMin, wideMax);
        ranges.push_back (r);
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
            if (p == nullptr || amount < r.minAmount)
                continue;

            const auto& range = p->getNormalisableRange();
            const float current = p->convertFrom0to1 (p->getValue());
            const bool discrete = p->isDiscrete() || p->isBoolean();
            const bool open = r.fullRangeAtMaxAmount && amount >= 0.999f;
            const bool wide = amount >= r.wideFromAmount;
            const float lo = open ? range.start : (wide ? r.wideMin : r.min);
            const float hi = open ? range.end   : (wide ? r.wideMax : r.max);
            float v = pick (current, lo, hi, amount, discrete, rng);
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
