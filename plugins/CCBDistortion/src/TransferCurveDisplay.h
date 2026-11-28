#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "dsp/DistortionProcessor.h"

/** Petit ecran "oscilloscope neon fatigue" : la courbe de transfert de la
    saturation (entree -> sortie), recalculee en direct a partir des memes
    fonctions que le DSP (mode, drive, character, bias). Deux points lumineux
    suivent le niveau reel du signal sur la courbe. */
class TransferCurveDisplay : public juce::Component,
                             public juce::SettableTooltipClient,
                             private juce::Timer
{
public:
    TransferCurveDisplay (juce::AudioProcessorValueTreeState& state, ccb::DistortionProcessor& dsp, juce::Colour accent);

    void paint (juce::Graphics&) override;
    void resized() override { rebuild(); }

private:
    void timerCallback() override;
    void rebuild();
    juce::Point<float> toScreen (float x, float y) const;

    ccb::DistortionProcessor& dsp;
    std::atomic<float>* pDrive;
    std::atomic<float>* pMode;
    std::atomic<float>* pChar;
    std::atomic<float>* pBias;

    juce::Colour accent;
    juce::Path curve, ghost;
    float lastDrive = -1.0f, lastMode = -1.0f, lastChar = -1.0f, lastBias = -1.0f;
    float displayScale = 1.0f;   // normalisation verticale (la courbe tient toujours dans l'ecran)
    float level = 0.0f;          // niveau d'entree affiche (avec retombee)
    float flicker = 1.0f;
    juce::Random rng { 0x5EED };
    juce::Rectangle<float> screen;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransferCurveDisplay)
};
