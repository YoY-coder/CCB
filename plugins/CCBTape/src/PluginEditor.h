#pragma once

#include "PluginProcessor.h"
#include "ui/CCBPluginEditor.h"
#include "panels/TapePanel.h"

/** Interface de CCB Tape : affiche simplement le panneau de module TapePanel
    (le meme que celui qu'utilisera CCB Rack). */
class CCBTapeEditor : public ccb::CCBPluginEditor
{
public:
    explicit CCBTapeEditor (CCBTapeProcessor& p)
        : ccb::CCBPluginEditor (p, std::make_unique<ccb::TapePanel> (p.getState(), p.getTape(), &p.getScopeTap(),
                                                                       CCBTapeProcessor::rndAmountID),
                                p.uiWidth, p.uiHeight)
    {
    }
};
