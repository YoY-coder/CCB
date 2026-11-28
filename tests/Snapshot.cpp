// Ouvre un plugin CCB sans DAW, en fait des captures PNG et verifie que
// l'interface s'ouvre, se rouvre et retrouve sa taille apres rechargement.
//   CCB<Nom>Snapshot <dossier>
// Le plugin est choisi a la compilation (tests/CMakeLists.txt) :
//   CCB_SNAP_PROCESSOR = classe du processeur, CCB_SNAP_PREFIX = debut des noms de fichiers.
#include "StateFixture.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

static bool save (juce::Component& c, const juce::File& f, float scale)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    f.deleteFile();
    juce::FileOutputStream out (f);
    return juce::PNGImageFormat().writeImageToStream (img, out);
}

int main (int argc, char** argv)
{
    if (argc > 1 && juce::String (argv[1]) == "--etat")
        return ccbtest::stateFixtureMain<CCB_SNAP_PROCESSOR> (argc, argv);

    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    int failures = 0;

    auto proc = std::make_unique<CCB_SNAP_PROCESSOR>();
    proc->prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    for (int i = 0; i < 40; ++i) { buf.clear(); proc->processBlock (buf, midi); }

    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
        save (*ed, dir.getChildFile (CCB_SNAP_PREFIX "_1000x600.png"), 2.0f);
        ed->setSize (1400, 840);
        save (*ed, dir.getChildFile (CCB_SNAP_PREFIX "_1400x840.png"), 1.0f);
        std::printf ("taille apres agrandissement : %d x %d\n", ed->getWidth(), ed->getHeight());
    }

#if CCB_SNAP_DELAY
    // CCB Delay : un signal qui joue, puis une capture par mode, et le tiroir ouvert.
    {
        auto& st = proc->getState();
        auto set = [&st] (const char* id, float v) { auto* p = st.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };
        auto feed = [&] (CCBDelayEditor& ed, int blocks)
        {
            static int t = 0;
            for (int b = 0; b < blocks; ++b)
            {
                for (int i = 0; i < 512; ++i, ++t)
                {
                    const float env = std::exp (-(float) (t % 24000) / 5000.0f);
                    const float v = 0.5f * env * std::sin (0.0571f * (float) t);
                    buf.setSample (0, i, v);
                    buf.setSample (1, i, v * 0.8f);
                }
                proc->processBlock (buf, midi);
                ed.advanceDisplay (512.0f / 48000.0f);
            }
        };
        std::unique_ptr<juce::AudioProcessorEditor> base (proc->createEditor());
        auto& ed = *dynamic_cast<CCBDelayEditor*> (base.get());
        ed.setSize (1000, 600);
        feed (ed, 30);
        save (ed, dir.getChildFile ("ccb_delay_stereo.png"), 2.0f);
        set ("dly_mode", 1.0f); set ("dly_tone", -45.0f); set ("dly_feedback", 62.0f);
        feed (ed, 30);
        save (ed, dir.getChildFile ("ccb_delay_pingpong.png"), 2.0f);
        set ("dly_mode", 2.0f); set ("dly_tone", 55.0f); set ("dly_offset", 22.0f); set ("dly_age", 80.0f); set ("dly_msFocus", 20.0f);
        feed (ed, 30);
        save (ed, dir.getChildFile ("ccb_delay_midside.png"), 2.0f);
        set ("dly_mode", 0.0f); set ("dly_sync", 0.0f); set ("dly_time", 420.0f); set ("dly_tone", 0.0f); set ("dly_age", 25.0f);
        ed.setDrawerOpenImmediately (true);
        feed (ed, 10);
        save (ed, dir.getChildFile ("ccb_delay_tiroir.png"), 2.0f);
        ed.setDrawerOpenImmediately (false);
        for (auto* id : { "dly_mode", "dly_sync", "dly_time", "dly_tone", "dly_age", "dly_feedback", "dly_offset", "dly_msFocus" })
        {
            auto* p = st.getParameter (id);
            p->setValueNotifyingHost (p->getDefaultValue());
        }
        ed.setSize (1400, 840);
    }
#endif

    // Sauvegarde, nouvelle instance, rechargement : la taille doit revenir
    juce::MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<CCB_SNAP_PROCESSOR>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor());
        const bool ok = ed->getWidth() == 1400 && ed->getHeight() == 840;
        std::printf ("[%s] taille retrouvee apres rechargement : %d x %d\n", ok ? "OK " : "ECHEC", ed->getWidth(), ed->getHeight());
        failures += ok ? 0 : 1;
    }
    // Rouvrir plusieurs fois
    for (int i = 0; i < 5; ++i) { std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor()); }
    std::printf ("[OK ] interface ouverte et refermee 5 fois\n");

    // Etat corrompu : ne doit pas planter
    const char junk[] = "pas un etat valide";
    proc2->setStateInformation (junk, (int) sizeof (junk));
    std::printf ("[OK ] etat corrompu ignore sans plantage\n");

    return failures;
}
