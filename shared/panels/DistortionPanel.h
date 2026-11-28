#pragma once

#include "ui/CCBModuleLayout.h"
#include "ui/CCBInteractiveScreen.h"
#include "ui/CCBModeIcons.h"
#include "ui/CCBValueReadout.h"
#include "dsp/DistortionProcessor.h"
#include "util/ScopeTap.h"

namespace ccb
{

/** Ecran de CCB Distortion : grande courbe de transfert neon (calculee avec
    les memes fonctions que le DSP), et en fond un oscilloscope de la sortie.
    Deux points lumineux suivent le niveau reel sur la courbe.
    Glisser horizontalement = Drive, verticalement = Character,
    Alt + glisser = Bias (la courbe se deforme et se decentre). */
class DistortionScreen : public CCBInteractiveScreen
{
public:
    DistortionScreen (juce::AudioProcessorValueTreeState& state, DistortionProcessor& dsp, const ScopeTap* tap, juce::Colour accent);

protected:
    void paintContent (juce::Graphics&) override;
    void tick (float seconds) override;

private:
    void rebuild();
    juce::Point<float> toScreen (float x, float y) const;
    juce::Rectangle<float> plot() const;

    DistortionProcessor& dsp;
    const ScopeTap* tap;
    std::atomic<float> *pDrive, *pMode, *pChar, *pBias;
    float lastDrive = -1.0f, lastMode = -1.0f, lastChar = -1.0f, lastBias = -1.0f;
    juce::Path curve, ghost;
    float displayScale = 1.0f, level = 0.0f, flicker = 1.0f;
    static constexpr int scopeSamples = 1536;
    float scope[scopeSamples] {};
    juce::Random rng { 0x5EED };
};

/** Panneau complet de CCB Distortion (reutilisable tel quel dans CCB Rack). */
class DistortionPanel : public CCBModuleLayout
{
public:
    DistortionPanel (juce::AudioProcessorValueTreeState& state, DistortionProcessor& dsp, const ScopeTap* tap,
                     const juce::String& rndAmountID);

    DistortionScreen screen;
    CCBModeIcons modeIcons;
    CCBValueReadout driveReadout, characterReadout, biasReadout;
    CCBKnob drive, character, tight, tone, mix;
    CCBKnob bias, downsample, lowpass;
    CCBToggle autoGain;
    CCBChoice oversampling;
};

} // namespace ccb
