#pragma once

#include "ui/CCBModuleLayout.h"
#include "ui/CCBInteractiveScreen.h"
#include "ui/CCBModeIcons.h"
#include "ui/CCBValueReadout.h"
#include "ui/CCBNoiseScope.h"
#include "ui/CCBNoiseIcon.h"
#include "dsp/NoiseProcessor.h"

namespace ccb
{

class NoiseScreen;

/** Reglages detailles d'un slot (Texture, Age, HP, LP, Width, Env Follow),
    dans un petit panneau flottant au-dessus de l'ecran. */
class NoiseSlotDetail : public juce::Component
{
public:
    NoiseSlotDetail (juce::AudioProcessorValueTreeState& state, int slot, juce::Colour accent);
    void paint (juce::Graphics&) override;
    void resized() override;

    int slot;
    CCBKnob texture, age, hp, lp, width;
    CCBToggle envFollow;
    juce::TextButton close;

private:
    juce::Colour accent;
};

/** Grande carte visuelle d'un slot de bruit, dans l'ecran.
      - icones de type (ou clic sur la grande icone animee = type suivant) ;
      - glisser verticalement sur la carte = Level (Shift = fin, double-clic = defaut) ;
      - clic droit = active / coupe le slot ;
      - simple clic = ouvre les reglages detailles. */
class NoiseSlotCard : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    NoiseSlotCard (juce::AudioProcessorValueTreeState& state, const NoiseProcessor& noise, int slot, juce::Colour accent);
    ~NoiseSlotCard() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    std::function<void (int slot)> onOpenDetail;

    int slot;
    CCBModeIcons typeIcons;
    CCBNoiseIcon icon;
    CCBValueReadout levelReadout;

private:
    void timerCallback() override;
    bool isOn() const;

    juce::AudioProcessorValueTreeState& state;
    const NoiseProcessor& noise;
    juce::Colour accent;
    juce::RangedAudioParameter *pOn, *pLevel, *pType;
    std::atomic<float>* pEnvFollow;
    float levelStart = 0.0f, accum = 0.0f, activity = 0.0f;
    juce::Point<float> lastPos;
    bool dragged = false;
};

/** Ecran de CCB Noise : l'oscilloscope defilant (enveloppe du signal et niveau
    du bruit, ligne de Threshold deplacable) et les deux cartes de slot. */
class NoiseScreen : public CCBInteractiveScreen
{
public:
    NoiseScreen (juce::AudioProcessorValueTreeState& state, const NoiseProcessor& noise, juce::Colour accent);

    void resized() override;
    void openDetail (int slot);
    void closeDetail();

    CCBNoiseScope scope;
    NoiseSlotCard cardA, cardB;
    NoiseSlotDetail detailA, detailB;

protected:
    void paintContent (juce::Graphics&) override {}
    juce::Rectangle<float> dragArea() const override { return {}; }
};

/** Panneau complet de CCB Noise (reutilisable tel quel dans CCB Rack). */
class NoisePanel : public CCBModuleLayout
{
public:
    NoisePanel (juce::AudioProcessorValueTreeState& state, const NoiseProcessor& noise, const juce::String& rndAmountID);

    NoiseScreen screen;
    CCBKnob envAmount, attack, release, floor, mix;
    CCBChoice detectSource, humFreq;
    CCBKnob detectHpf, sensitivity, envToTone, dry;
    CCBToggle noiseOnly, stopWithTransport;
};

} // namespace ccb
