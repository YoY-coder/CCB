#include "PluginEditor.h"
#include "ui/panels/FilterPanel.h"

namespace
{
    std::unique_ptr<ccb::CCBModuleLayout> makePanel (CCBFilterProcessor& p)
    {
        using IDs = ccb::FilterProcessor::IDs;
        ccb::CCBModuleLayout::Context ctx { p.getState(), IDs::output, IDs::bypass, CCBFilterProcessor::rndAmountID,
                                            &p.drawerOpen,
                                            [&p] { return p.getSampleRate(); },
                                            [&p] { return p.getLatencySamples(); } };
        return std::make_unique<ccb::FilterPanel> (ctx, p.getFilter(), CCBFilterProcessor::analyzerID, JucePlugin_VersionString);
    }
}

CCBFilterEditor::CCBFilterEditor (CCBFilterProcessor& p)
    : ccb::CCBModuleEditor (p, makePanel (p), p.uiWidth, p.uiHeight)
{
}
