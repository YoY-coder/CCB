#include "PluginEditor.h"
#include "ui/panels/CompPanel.h"

namespace
{
    std::unique_ptr<ccb::CCBModuleLayout> makePanel (CCBCompProcessor& p)
    {
        using IDs = ccb::CompProcessor::IDs;
        ccb::CCBModuleLayout::Context ctx { p.getState(), IDs::output, IDs::bypass, CCBCompProcessor::rndAmountID,
                                            &p.drawerOpen,
                                            [&p] { return p.getSampleRate(); },
                                            [&p] { return p.getLatencySamples(); } };
        return std::make_unique<ccb::CompPanel> (ctx, p.getComp(), CCBCompProcessor::meterSourceID, JucePlugin_VersionString);
    }
}

CCBCompEditor::CCBCompEditor (CCBCompProcessor& p)
    : ccb::CCBModuleEditor (p, makePanel (p), p.uiWidth, p.uiHeight)
{
}
