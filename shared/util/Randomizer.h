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
        /** Plage elargie, atteinte progressivement quand Amount est eleve
            (au-dessus de wideFrom). Par defaut identique a la plage normale. */
        float wideMin = 0.0f, wideMax = 1.0f;
        /** A Amount = 100 %, la plage s'ouvre a toute la course du parametre
            (ex. drive a fond permis seulement a 100 %). Desactive par defaut. */
        bool fullRangeAtMaxAmount = false;
        /** En dessous de cet Amount (0..1), le parametre n'est pas touche
            (ex. un mode extreme reserve aux grands tirages). */
        float minAmount = 0.0f;

        /** Plage effective pour un Amount donne (0..1). */
        juce::Range<float> forAmount (float amount) const noexcept
        {
            const float t = juce::jlimit (0.0f, 1.0f, (amount - wideFrom) / (1.0f - wideFrom));
            const float k = t * t * (3.0f - 2.0f * t);
            return { min + (wideMin - min) * k, max + (wideMax - max) * k };
        }
    };

    /** Au-dessus de cet Amount, les plages elargies commencent a s'ouvrir. */
    static constexpr float wideFrom = 0.7f;

    void add (const juce::String& paramID, float min, float max)
    {
        push (paramID, min, max, min, max, false, 0.0f);
    }

    /** fullRangeAtMaxAmount : voir Range. */
    void add (const juce::String& paramID, float min, float max, bool fullRangeAtMaxAmount)
    {
        push (paramID, min, max, min, max, fullRangeAtMaxAmount, 0.0f);
    }

    /** minAmount : voir Range. */
    void add (const juce::String& paramID, float min, float max, float minAmount)
    {
        push (paramID, min, max, min, max, false, minAmount);
    }

    /** Variante avec une plage plus large, utilisee seulement quand Amount est eleve
        (ex. niveaux de bruit discrets par defaut, extremes possibles a 100 %). */
    void add (const juce::String& paramID, float min, float max, float wideMin, float wideMax)
    {
        push (paramID, min, max, wideMin, wideMax, false, 0.0f);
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
            const auto span = r.forAmount (amount);
            float v = pick (current, open ? range.start : span.getStart(), open ? range.end : span.getEnd(),
                            amount, discrete, rng);
            v = juce::jlimit (range.start, range.end, v);

            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (v));
            p->endChangeGesture();
        }
    }

private:
    void push (const juce::String& id, float min, float max, float wideMin, float wideMax, bool full, float minAmount)
    {
        Range r;
        r.paramID = id;
        r.min = juce::jmin (min, max);         r.max = juce::jmax (min, max);
        r.wideMin = juce::jmin (wideMin, wideMax); r.wideMax = juce::jmax (wideMin, wideMax);
        r.fullRangeAtMaxAmount = full;
        r.minAmount = minAmount;
        ranges.push_back (r);
    }

    std::vector<Range> ranges;
};

} // namespace ccb
