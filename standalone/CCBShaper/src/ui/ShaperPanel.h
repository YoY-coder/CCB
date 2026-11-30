#pragma once

#include "ui/CCBModuleLayout.h"
#include "ShaperScreen.h"
#include "SlotBar.h"

class CCBShaperProcessor;

namespace shaper
{

/** Panneau de module de CCB Shaper (meme gabarit que le reste de la suite).
    En-tete : les 8 slots de pattern. Ecran : grille + barres. Facade : Depth, Mix,
    Smooth, Swing, Chaos, Density. Tiroir : Output, Bypass, GEN + Chaos. */
class ShaperPanel : public ccb::CCBModuleLayout
{
public:
    ShaperPanel (const Context&, CCBShaperProcessor&, const juce::String& version);

    void tick() override;
    juce::String footerHints() const override;
    void randomize() override;
    void resized() override;

    ShaperScreen screen;
    SlotBar slots;

private:
    CCBShaperProcessor& proc;
    ccb::CCBKnob depth, mix, smooth, swing, chaos, density;
};

} // namespace shaper
