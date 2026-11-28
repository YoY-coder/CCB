#include "PluginEditor.h"
#include "ui/panels/DistortionPanel.h"

namespace
{
    std::unique_ptr<ccb::CCBModuleLayout> makePanel (CCBDistortionProcessor& p)
    {
        using IDs = ccb::DistortionProcessor::IDs;
        ccb::CCBModuleLayout::Context ctx { p.getState(), IDs::output, IDs::bypass, CCBDistortionProcessor::rndAmountID,
                                            &p.drawerOpen,
                                            [&p] { return p.getSampleRate(); },
                                            [&p] { return p.getLatencySamples(); } };
        return std::make_unique<ccb::DistortionPanel> (ctx, p.getDistortion(), p.outputTap, JucePlugin_VersionString);
    }
}

CCBDistortionEditor::CCBDistortionEditor (CCBDistortionProcessor& p)
    : ccb::CCBModuleEditor (p, makePanel (p), p.uiWidth, p.uiHeight)
{
}
