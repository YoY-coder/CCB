#pragma once

#include "PluginProcessor.h"
#include "ui/CCBPluginEditor.h"
#include "panels/DistortionPanel.h"

/** Interface de CCB Distortion : affiche simplement le panneau de module
    DistortionPanel (le meme que celui qu'utilisera CCB Rack). */
class CCBDistortionEditor : public ccb::CCBPluginEditor
{
public:
    explicit CCBDistortionEditor (CCBDistortionProcessor& p)
        : ccb::CCBPluginEditor (p, std::make_unique<ccb::DistortionPanel> (p.getState(), p.getDistortion(), &p.getScopeTap(),
                                                                             CCBDistortionProcessor::rndAmountID),
                                p.uiWidth, p.uiHeight)
    {
    }
};
