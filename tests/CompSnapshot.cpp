// Ouvre CCB Comp sans DAW, en fait des captures PNG (un modele par capture) et
// verifie que l'interface s'ouvre, se rouvre et retrouve sa taille apres rechargement.
//   CCBCompSnapshot <dossier>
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

/** Fait passer un signal qui respire (accords qui frappent) pour animer les vu-metres. */
static void feed (CCBCompProcessor& p, CCBCompEditor& ed, int blocks)
{
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    static int t = 0;
    for (int b = 0; b < blocks; ++b)
    {
        for (int i = 0; i < 512; ++i, ++t)
        {
            const float env = std::exp (-(float) (t % 24000) / 9000.0f);
            const float v = 0.6f * env * std::sin (0.0571f * (float) t) + 0.2f * env * std::sin (0.0857f * (float) t);
            buf.setSample (0, i, v);
            buf.setSample (1, i, v * 0.9f);
        }
        p.processBlock (buf, midi);
        ed.advanceMeters (512.0f / 48000.0f, b % 2 == 0 ? 1 : 0);
    }
}

int main (int argc, char** argv)
{
    if (argc > 1 && juce::String (argv[1]) == "--etat")
        return ccbtest::stateFixtureMain<CCBCompProcessor> (argc, argv);

    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    int failures = 0;

    auto proc = std::make_unique<CCBCompProcessor>();
    proc->prepareToPlay (48000.0, 512);
    auto& st = proc->getState();
    auto set = [&] (const char* id, float v) { auto* p = st.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    set (ccb::CompProcessor::IDs::threshold, -30.0f);

    // Les textes d'Attack / Release / Ratio suivent le modele
    for (int m = 0; m < 3; ++m)
    {
        set (ccb::CompProcessor::IDs::mode, (float) m);
        auto* a = st.getParameter (ccb::CompProcessor::IDs::attack);
        auto* r = st.getParameter (ccb::CompProcessor::IDs::release);
        auto* q = st.getParameter (ccb::CompProcessor::IDs::ratio);
        std::printf ("modele %d : attack %s / release %s / ratio %s (min %s, max %s)\n", m,
                     a->getCurrentValueAsText().toRawUTF8(), r->getCurrentValueAsText().toRawUTF8(),
                     q->getCurrentValueAsText().toRawUTF8(), a->getText (0.0f, 32).toRawUTF8(), a->getText (1.0f, 32).toRawUTF8());
    }

    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
        auto& ce = dynamic_cast<CCBCompEditor&> (*ed);
        const char* names[] = { "opto", "vca", "fet" };
        for (int m = 0; m < 3; ++m)
        {
            set (ccb::CompProcessor::IDs::mode, (float) m);
            if (m == 2) set (ccb::CompProcessor::IDs::allButtons, 1.0f);
            feed (*proc, ce, 400);
            save (*ed, dir.getChildFile (juce::String ("ccb_comp_") + names[m] + ".png"), 2.0f);
        }
        set (CCBCompProcessor::meterSourceID, 2.0f);
        feed (*proc, ce, 60);
        ed->setSize (1540, 980);
        save (*ed, dir.getChildFile ("ccb_comp_1540x980_out.png"), 1.0f);
        std::printf ("taille apres agrandissement : %d x %d\n", ed->getWidth(), ed->getHeight());
    }

    juce::MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<CCBCompProcessor>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor());
        const bool ok = ed->getWidth() == 1540 && ed->getHeight() == 980;
        std::printf ("[%s] taille retrouvee apres rechargement : %d x %d\n", ok ? "OK " : "ECHEC", ed->getWidth(), ed->getHeight());
        failures += ok ? 0 : 1;
        const int mode = (int) proc2->getState().getRawParameterValue (ccb::CompProcessor::IDs::mode)->load();
        const bool okMode = mode == 2;
        std::printf ("[%s] reglages retrouves apres rechargement (modele FET)\n", okMode ? "OK " : "ECHEC");
        failures += okMode ? 0 : 1;
    }
    for (int i = 0; i < 5; ++i) { std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor()); }
    std::printf ("[OK ] interface ouverte et refermee 5 fois\n");

    const char junk[] = "pas un etat valide";
    proc2->setStateInformation (junk, (int) sizeof (junk));
    std::printf ("[OK ] etat corrompu ignore sans plantage\n");
    return failures;
}
