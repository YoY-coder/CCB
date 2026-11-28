#include "PluginEditor.h"
#include "ui/panels/DelayPanel.h"

namespace
{
    std::unique_ptr<ccb::CCBModuleLayout> makePanel (CCBDelayProcessor& p)
    {
        using IDs = ccb::DelayProcessor::IDs;
        ccb::CCBModuleLayout::Context ctx { p.getState(), IDs::output, IDs::bypass, CCBDelayProcessor::rndAmountID,
                                            &p.drawerOpen,
                                            [&p] { return p.getSampleRate(); },
                                            [&p] { return p.getLatencySamples(); } };
        return std::make_unique<ccb::DelayPanel> (ctx, p.getDelay(), [&p] { return p.hasHostTempo(); }, JucePlugin_VersionString);
    }
}

CCBDelayEditor::CCBDelayEditor (CCBDelayProcessor& p)
    : ccb::CCBModuleEditor (p, makePanel (p), p.uiWidth, p.uiHeight)
{
}
