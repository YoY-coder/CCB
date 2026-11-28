// Ouvre CCB Noise sans DAW, en fait des captures PNG et verifie que
// l'interface s'ouvre, se rouvre et retrouve sa taille apres rechargement.
//   CCBNoiseSnapshot <dossier>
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

/** Fait tourner la boucle de messages un moment (animations, oscilloscope). */
static void pump (int ms)
{
    juce::MessageManager::getInstance()->runDispatchLoopUntil (ms);
}

int main (int argc, char** argv)
{
    if (argc > 1 && juce::String (argv[1]) == "--etat")
        return ccbtest::stateFixtureMain<CCBNoiseProcessor> (argc, argv);

    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    int failures = 0;

    auto proc = std::make_unique<CCBNoiseProcessor>();
    proc->prepareToPlay (48000.0, 512);
    // Slot B actif pour la capture
    proc->getState().getParameter (ccb::NoiseProcessor::IDs::b.on)->setValueNotifyingHost (1.0f);
    proc->getState().getParameter (ccb::NoiseProcessor::IDs::b.level)->setValueNotifyingHost (0.55f);

    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    double t = 0.0;
    auto feed = [&] (int blocks)
    {
        for (int b = 0; b < blocks; ++b)
        {
            for (int i = 0; i < 512; ++i, t += 1.0 / 48000.0)
            {
                // Notes de synthe avec des silences : on voit le bruit respirer
                const double tb = std::fmod (t, 1.2);
                const float env = tb < 0.6 ? (float) std::exp (-tb * 2.0) : 0.0f;
                const float v = 0.4f * env * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * t);
                buf.setSample (0, i, v);
                buf.setSample (1, i, v);
            }
            proc->processBlock (buf, midi);
        }
    };

    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
        ed->setVisible (true);
        for (int k = 0; k < 90; ++k) { feed (2); pump (16); }   // ~3 s d'audio, ~1.5 s d'affichage
        save (*ed, dir.getChildFile ("ccb_noise_1120x720.png"), 2.0f);
        ed->setSize (1400, 900);
        save (*ed, dir.getChildFile ("ccb_noise_1400x900.png"), 1.0f);
        std::printf ("taille apres agrandissement : %d x %d\n", ed->getWidth(), ed->getHeight());

        // Autres types (icones Radio / Digital / Hum / Cassette...)
        auto setType = [&] (const char* id, int t)
        {
            auto* prm = proc->getState().getParameter (id);
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) t));
        };
        const int pairs[][2] = { { 4, 3 }, { 5, 2 }, { 6, 8 } };
        for (const auto& pr : pairs)
        {
            setType (ccb::NoiseProcessor::IDs::a.type, pr[0]);
            setType (ccb::NoiseProcessor::IDs::b.type, pr[1]);
            for (int k = 0; k < 30; ++k) { feed (2); pump (16); }
            save (*ed, dir.getChildFile ("ccb_noise_types_" + juce::String (pr[0]) + "_" + juce::String (pr[1]) + ".png"), 1.0f);
        }
    }

    // Sauvegarde, nouvelle instance, rechargement : la taille doit revenir
    juce::MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<CCBNoiseProcessor>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor());
        const bool ok = ed->getWidth() == 1400 && ed->getHeight() == 900;
        std::printf ("[%s] taille retrouvee apres rechargement : %d x %d\n", ok ? "OK " : "ECHEC", ed->getWidth(), ed->getHeight());
        failures += ok ? 0 : 1;
    }
    // Les parametres reviennent aussi
    {
        const bool ok = proc2->getState().getRawParameterValue (ccb::NoiseProcessor::IDs::b.on)->load() > 0.5f;
        std::printf ("[%s] parametres retrouves apres rechargement\n", ok ? "OK " : "ECHEC");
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
