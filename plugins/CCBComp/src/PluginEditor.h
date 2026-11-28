#pragma once

#include "PluginProcessor.h"
#include "ui/CCBPluginEditor.h"
#include "panels/CompPanel.h"

/** Interface de CCB Comp : affiche simplement le panneau de module CompPanel
    (le meme que celui qu'utilisera CCB Rack). */
class CCBCompEditor : public ccb::CCBPluginEditor
{
public:
    explicit CCBCompEditor (CCBCompProcessor& p)
        : ccb::CCBPluginEditor (p, std::make_unique<ccb::CompPanel> (p.getState(), p.getComp(),
                                                                       CCBCompProcessor::rndAmountID,
                                                                       CCBCompProcessor::meterSourceID),
                                p.uiWidth, p.uiHeight)
    {
    }
};
