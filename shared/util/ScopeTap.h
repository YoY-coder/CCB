#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>

namespace ccb
{

/** "Prise d'oscilloscope" : copie la sortie audio pour l'affichage, sans verrou.

    Le fil audio ecrit (push), l'interface lit (readLatest / readEnvelope).
    Ce n'est PAS du DSP : rien n'est modifie dans le son. Le processeur du
    plugin (ou plus tard CCB Rack) appelle push() apres le traitement.

    Deux memoires circulaires :
      - les derniers echantillons (mono, L+R/2) pour une forme d'onde ;
      - une enveloppe : la crete toutes les ~5 ms, pour les historiques longs. */
class ScopeTap
{
public:
    static constexpr int sampleCapacity = 4096;     // puissance de 2
    static constexpr int envCapacity    = 1024;     // ~5 s d'historique

    void prepare (double sampleRate) noexcept
    {
        envInterval = juce::jmax (1, (int) (sampleRate * 0.005));
        envCounter = 0;
        envPeak = 0.0f;
    }

    /** Fil audio. Aucune allocation, aucun verrou. */
    void push (const juce::AudioBuffer<float>& buffer) noexcept
    {
        const int n = buffer.getNumSamples();
        const int chs = juce::jmin (2, buffer.getNumChannels());
        if (chs == 0 || n == 0) return;
        const float* l = buffer.getReadPointer (0);
        const float* r = buffer.getReadPointer (chs > 1 ? 1 : 0);
        int w = sampleWrite.load (std::memory_order_relaxed);
        int ew = envWrite.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (l[i] + r[i]);
            samples[(size_t) (w & (sampleCapacity - 1))].store (std::isfinite (m) ? m : 0.0f, std::memory_order_relaxed);
            ++w;
            envPeak = juce::jmax (envPeak, std::abs (m));
            if (++envCounter >= envInterval)
            {
                env[(size_t) (ew & (envCapacity - 1))].store (std::isfinite (envPeak) ? envPeak : 0.0f, std::memory_order_relaxed);
                ++ew;
                envCounter = 0;
                envPeak = 0.0f;
            }
        }
        sampleWrite.store (w, std::memory_order_release);
        envWrite.store (ew, std::memory_order_release);
    }

    /** Interface : copie les `count` derniers echantillons (le plus ancien en premier). */
    void readLatest (float* dest, int count) const noexcept
    {
        count = juce::jmin (count, sampleCapacity);
        const int w = sampleWrite.load (std::memory_order_acquire);
        for (int i = 0; i < count; ++i)
            dest[i] = samples[(size_t) ((w - count + i) & (sampleCapacity - 1))].load (std::memory_order_relaxed);
    }

    /** Interface : copie les `count` dernieres cretes d'enveloppe (le plus ancien en premier). */
    void readEnvelope (float* dest, int count) const noexcept
    {
        count = juce::jmin (count, envCapacity);
        const int w = envWrite.load (std::memory_order_acquire);
        for (int i = 0; i < count; ++i)
            dest[i] = env[(size_t) ((w - count + i) & (envCapacity - 1))].load (std::memory_order_relaxed);
    }

    /** Nombre total de points d'enveloppe ecrits (sert a faire defiler a la bonne vitesse). */
    int envelopeCounter() const noexcept { return envWrite.load (std::memory_order_acquire); }

private:
    std::array<std::atomic<float>, sampleCapacity> samples {};
    std::array<std::atomic<float>, envCapacity> env {};
    std::atomic<int> sampleWrite { 0 }, envWrite { 0 };
    int envInterval = 240, envCounter = 0;
    float envPeak = 0.0f;
};

} // namespace ccb
