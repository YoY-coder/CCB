#include "PluginEditor.h"
#include "ui/panels/TapePanel.h"

namespace
{
    std::unique_ptr<ccb::CCBModuleLayout> makePanel (CCBTapeProcessor& p)
    {
        using IDs = ccb::TapeProcessor::IDs;
        ccb::CCBModuleLayout::Context ctx { p.getState(), IDs::output, IDs::bypass, CCBTapeProcessor::rndAmountID,
                                            &p.drawerOpen,
                                            [&p] { return p.getSampleRate(); },
                                            [&p] { return p.getLatencySamples(); } };
        return std::make_unique<ccb::TapePanel> (ctx, p.getTape(), p.outputTap, JucePlugin_VersionString);
    }
}

CCBTapeEditor::CCBTapeEditor (CCBTapeProcessor& p)
    : ccb::CCBModuleEditor (p, makePanel (p), p.uiWidth, p.uiHeight)
{
}
