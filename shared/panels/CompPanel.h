#pragma once

#include "ui/CCBModuleLayout.h"
#include "ui/CCBInteractiveScreen.h"
#include "ui/CCBModeIcons.h"
#include "ui/CCBValueReadout.h"
#include "ui/CCBVuMeter.h"
#include "dsp/CompProcessor.h"

namespace ccb
{

/** Ecran de CCB Comp.
    A gauche : le grand vu-metre a aiguille (GR / In / Out).
    A droite : la courbe de transfert entree -> sortie, interactive :
      - glisser le point de seuil horizontalement = Threshold ;
      - glisser la partie au-dessus du seuil verticalement = Ratio
        (cranté 4 / 8 / 12 / 20 en FET) ;
    un point lumineux montre le niveau courant sur la courbe, et
    l'historique de reduction de gain defile en fond. */
class CompScreen : public CCBInteractiveScreen
{
public:
    CompScreen (juce::AudioProcessorValueTreeState& state, const CompProcessor& comp, const juce::String& meterSourceID,
                juce::Colour accent);

    void resized() override;
    juce::Rectangle<float> curveArea() const;

    CCBVuMeter vu;
    CCBChoice meterSource;

protected:
    void paintContent (juce::Graphics&) override;
    void tick (float seconds) override;
    bool controlMouseDown (const juce::MouseEvent&) override;
    void controlMouseDrag (const juce::MouseEvent&) override;
    void controlMouseUp (const juce::MouseEvent&) override;
    bool controlDoubleClick (const juce::MouseEvent&) override;
    juce::String hintText() const override;
    juce::Rectangle<float> dragArea() const override { return curveArea(); }

private:
    float staticOut (float inDb) const;
    juce::Point<float> toScreen (float inDb, float outDb) const;
    float xToDb (float x) const;

    const CompProcessor& comp;
    std::atomic<float> *pMode, *pThr, *pRatio, *pKnee, *pAbm, *pBypass;
    enum class Grab { none, threshold, ratio } grab = Grab::none;
    float grabStart = 0.0f, grabAccum = 0.0f;

    static constexpr int historySize = 300;
    float grHistory[historySize] {};
    int historyWrite = 0;
    float levelDb = -100.0f;
    static constexpr float minDb = -60.0f;
};

/** Panneau complet de CCB Comp (reutilisable tel quel dans CCB Rack). */
class CompPanel : public CCBModuleLayout
{
public:
    CompPanel (juce::AudioProcessorValueTreeState& state, const CompProcessor& comp,
               const juce::String& rndAmountID, const juce::String& meterSourceID);

    void updateForMode (int mode);

    CompScreen screen;
    CCBModeIcons modeIcons, allButtonsIcon;
    CCBValueReadout thresholdReadout, ratioReadout;
    CCBKnob attack, release, color, makeup, mix;
    CCBKnob knee, detect, scHpf, stereoLink;
    CCBToggle autoRelease, autoMakeup;

private:
    std::unique_ptr<juce::ParameterAttachment> modeAtt;
};

} // namespace ccb
