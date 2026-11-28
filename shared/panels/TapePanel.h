#pragma once

#include "ui/CCBModuleLayout.h"
#include "ui/CCBInteractiveScreen.h"
#include "ui/CCBModeIcons.h"
#include "ui/CCBValueReadout.h"
#include "dsp/TapeProcessor.h"
#include "util/ScopeTap.h"

namespace ccb
{

/** Ecran de CCB Tape : fenetre de magnetophone.
    Les bobines tournent a la vitesse de bande (Speed), avec l'irregularite du
    wow et du flutter ; la forme d'onde de sortie s'imprime sur la bande a la
    tete de lecture et defile, ondule avec le wow et rougeoie avec la saturation.
    Glisser horizontalement = Drive, verticalement = Wow. */
class TapeScreen : public CCBInteractiveScreen
{
public:
    TapeScreen (juce::AudioProcessorValueTreeState& state, const TapeProcessor& tape, const ScopeTap* tap, juce::Colour accent);

protected:
    void paintContent (juce::Graphics&) override;
    void tick (float seconds) override;

private:
    void drawReel (juce::Graphics&, juce::Point<float> c, float flangeR, float packR, float angle);

    const TapeProcessor& tape;
    const ScopeTap* tap;
    std::atomic<float>* pSpeed;
    std::atomic<float>* pDrive;
    std::atomic<float>* pWow;
    std::atomic<float>* pFlutter;
    std::atomic<float>* pHiss;
    std::atomic<float>* pBypass;

    float angle = 0.0f, motion = 1.0f, wowPhase = 0.0f, pack = 0.5f, glowLevel = 0.0f;
    static constexpr int maxPoints = 400;
    float env[maxPoints] {};
    juce::Random rng { 0x7A9E };
};

/** Panneau complet de CCB Tape (reutilisable tel quel dans CCB Rack). */
class TapePanel : public CCBModuleLayout
{
public:
    TapePanel (juce::AudioProcessorValueTreeState& state, const TapeProcessor& tape, const ScopeTap* tap,
               const juce::String& rndAmountID);

    TapeScreen screen;
    CCBModeIcons speedIcons;
    CCBValueReadout driveReadout, wowReadout;
    CCBKnob drive, tone, wow, flutter, hiss, mix;
    CCBKnob wowRate, stereoDrift;
    CCBToggle autoGain;
    CCBChoice oversampling;
};

} // namespace ccb
