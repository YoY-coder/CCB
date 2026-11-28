#pragma once

#include "PluginProcessor.h"
#include "ui/CCBPluginEditor.h"
#include "panels/NoisePanel.h"

/** Interface de CCB Noise : affiche simplement le panneau de module NoisePanel
    (le meme que celui qu'utilisera CCB Rack). */
class CCBNoiseEditor : public ccb::CCBPluginEditor
{
public:
    explicit CCBNoiseEditor (CCBNoiseProcessor& p)
        : ccb::CCBPluginEditor (p, std::make_unique<ccb::NoisePanel> (p.getState(), p.getNoise(), CCBNoiseProcessor::rndAmountID),
                                p.uiWidth, p.uiHeight)
    {
    }
};
