#include "PluginEditor.h"
#include "ui/panels/CrushPanel.h"

namespace
{
    std::unique_ptr<ccb::CCBModuleLayout> makePanel (CCBCrushProcessor& p)
    {
        using IDs = ccb::CrushProcessor::IDs;
        ccb::CCBModuleLayout::Context ctx { p.getState(), IDs::output, IDs::bypass, CCBCrushProcessor::rndAmountID,
                                            &p.drawerOpen,
                                            [&p] { return p.getSampleRate(); },
                                            [&p] { return p.getLatencySamples(); } };
        return std::make_unique<ccb::CrushPanel> (ctx, p.getCrush(), JucePlugin_VersionString);
    }
}

CCBCrushEditor::CCBCrushEditor (CCBCrushProcessor& p)
    : ccb::CCBModuleEditor (p, makePanel (p), p.uiWidth, p.uiHeight)
{
}
