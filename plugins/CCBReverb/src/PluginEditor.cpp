#include "PluginEditor.h"
#include "ui/panels/ReverbPanel.h"

namespace
{
    std::unique_ptr<ccb::CCBModuleLayout> makePanel (CCBReverbProcessor& p)
    {
        using IDs = ccb::ReverbProcessor::IDs;
        ccb::CCBModuleLayout::Context ctx { p.getState(), IDs::output, IDs::bypass, CCBReverbProcessor::rndAmountID,
                                            &p.drawerOpen,
                                            [&p] { return p.getSampleRate(); },
                                            [&p] { return p.getLatencySamples(); } };
        return std::make_unique<ccb::ReverbPanel> (ctx, p.getReverb(), [&p] { return p.hasHostTempo(); }, JucePlugin_VersionString);
    }
}

CCBReverbEditor::CCBReverbEditor (CCBReverbProcessor& p)
    : ccb::CCBModuleEditor (p, makePanel (p), p.uiWidth, p.uiHeight)
{
}
