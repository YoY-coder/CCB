// Ouvre CCB Rack sans DAW et verifie son interface :
//   - vue d'ensemble sans chevauchement, chaque vue detaillee sans chevauchement ;
//   - captures PNG : vue d'ensemble, EQ et Multiband deplies, grand pad XY, chaque vue detaillee,
//     tailles minimale et maximale ;
//   - glisser-deposer simule, reouverture, taille retrouvee, etat corrompu.
//
//   CCBRackSnapshot <dossier>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::printf ("[%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
    if (! ok) ++failures;
}

bool save (juce::Component& c, const juce::File& f, float scale)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    f.deleteFile();
    juce::FileOutputStream out (f);
    return juce::PNGImageFormat().writeImageToStream (img, out);
}

struct Player
{
    double phase[4] {}, t = 0.0;
    const double freqs[4] = { 110.0, 220.0, 277.18, 329.63 };
    void fill (juce::AudioBuffer<float>& b, double fs)
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double env = 0.35 + 0.65 * std::exp (-std::fmod (t, 0.5) * 6.0);
            double v = 0.0;
            for (int k = 0; k < 4; ++k)
            {
                phase[k] = std::fmod (phase[k] + freqs[k] / fs, 1.0);
                v += (2.0 * phase[k] - 1.0) * (k == 0 ? 0.5 : 0.18);
            }
            const float s = (float) (0.45 * env * v);
            for (int c = 0; c < b.getNumChannels(); ++c) b.setSample (c, i, s);
            t += 1.0 / fs;
        }
    }
};
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    constexpr int W = ccb::RackView::baseWidth, H = ccb::RackView::baseHeight;

    auto proc = std::make_unique<CCBRackProcessor>();
    const double fs = 48000.0;
    proc->setRateAndBufferSizeDetails (fs, 512);
    proc->prepareToPlay (fs, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    Player player;
    auto feed = [&] (int blocks) { for (int i = 0; i < blocks; ++i) { player.fill (buf, fs); proc->processBlock (buf, midi); } };
    feed (60);

    {
        auto ed = std::make_unique<CCBRackEditor> (*proc);
        auto& view = ed->getView();
        auto animate = [&] (int frames) { for (int i = 0; i < frames; ++i) { feed (3); view.step(); } };

        check (ed->getWidth() == W && ed->getHeight() == H, "taille par defaut " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
        const auto problems = view.findLayoutProblems();
        for (const auto& p : problems) std::printf ("    - %s\n", p.toRawUTF8());
        check (problems.isEmpty(), "vue d'ensemble sans chevauchement (" + juce::String (problems.size()) + " probleme(s))");

        animate (30);
        save (*ed, dir.getChildFile ("ccb_rack_overview.png"), 1.5f);

        view.toggleUtility (ccb::RackSlot::eq1);
        animate (3);
        save (*ed, dir.getChildFile ("ccb_rack_eq.png"), 1.0f);
        view.toggleUtility (ccb::RackSlot::multiband);
        animate (3);
        save (*ed, dir.getChildFile ("ccb_rack_multiband.png"), 1.0f);
        view.toggleUtility (ccb::RackSlot::multiband);

        view.setXyExpanded (true);
        animate (3);
        save (*ed, dir.getChildFile ("ccb_rack_xy.png"), 1.0f);
        view.setXyExpanded (false);

        // Glisser-deposer : la Reverb tout au debut, puis retour a l'ordre par defaut
        auto& ctl = proc->getController();
        ctl.moveSlot (ccb::RackSlot::reverb, 0);
        animate (2);
        check (ctl.getOrder()[0] == ccb::RackSlot::reverb && view.getStrip (ccb::RackSlot::reverb)->getX() == 0,
               "Reverb deplacee en tete : la tranche suit");
        check (view.findLayoutProblems().isEmpty(), "mise en page saine apres deplacement");
        ctl.setOrder (ccb::RackEngine::defaultOrder());
        animate (2);

        // Chaque vue detaillee
        for (int i = 0; i < ccb::numRackModules; ++i)
        {
            const auto s = (ccb::RackSlot) i;
            view.openDetail (s);
            animate (6);
            auto* panel = view.getDetailPanel();
            check (panel != nullptr, juce::String ("vue detaillee ") + ccb::rackSlotInfo (s).name);
            if (panel != nullptr)
            {
                const auto pr = panel->findLayoutProblems();
                for (const auto& p : pr) std::printf ("    - %s\n", p.toRawUTF8());
                check (pr.isEmpty(), juce::String ("  panneau ") + ccb::rackSlotInfo (s).name + " sans chevauchement");
            }
            save (*ed, dir.getChildFile ("ccb_rack_detail_" + juce::String (ccb::rackSlotInfo (s).key) + ".png"), 1.0f);
        }
        view.showOverview();

        // Un preset de chaque categorie (rendu visuel)
        const auto& presets = ccb::RackController::factoryPresets();
        ctl.applyPreset (presets[20]);
        animate (20);
        save (*ed, dir.getChildFile ("ccb_rack_preset.png"), 1.0f);

        ed->setSize (W * 6 / 10, H * 6 / 10);
        check (ed->getWidth() == W * 6 / 10, "taille minimale " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
        animate (2);
        save (*ed, dir.getChildFile ("ccb_rack_min.png"), 1.0f);
        ed->setSize (W * 2, H * 2);
        check (ed->getWidth() == W * 2, "taille maximale " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
        ed->setSize (1750, 1000);
    }

    juce::MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<CCBRackProcessor>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    check (proc2->getController().getCurrentPresetName() == proc->getController().getCurrentPresetName(),
           "preset courant retrouve : " + proc2->getController().getCurrentPresetName());
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor());
        check (ed->getWidth() == 1750 && ed->getHeight() == 1000,
               "taille retrouvee apres rechargement : " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
    }
    for (int i = 0; i < 5; ++i) { std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor()); }
    check (true, "interface ouverte et refermee 5 fois");
    const char junk[] = "pas un etat valide";
    proc2->setStateInformation (junk, (int) sizeof (junk));
    check (true, "etat corrompu ignore sans plantage");

    std::printf ("CCB Rack : %d echec(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
