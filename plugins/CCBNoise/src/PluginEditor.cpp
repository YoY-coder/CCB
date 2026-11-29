#include "PluginEditor.h"
#include "ui/panels/NoisePanel.h"

namespace
{
    std::unique_ptr<ccb::CCBModuleLayout> makePanel (CCBNoiseProcessor& p)
    {
        using IDs = ccb::NoiseProcessor::IDs;
        ccb::CCBModuleLayout::Context ctx { p.getState(), IDs::output, IDs::bypass, CCBNoiseProcessor::rndAmountID,
                                            &p.drawerOpen,
                                            [&p] { return p.getSampleRate(); },
                                            [&p] { return p.getLatencySamples(); } };
        return std::make_unique<ccb::NoisePanel> (ctx, p.getNoise(), JucePlugin_VersionString);
    }
}

CCBNoiseEditor::CCBNoiseEditor (CCBNoiseProcessor& p)
    : ccb::CCBModuleEditor (p, makePanel (p), p.uiWidth, p.uiHeight)
{
}
