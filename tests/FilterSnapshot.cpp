// Ouvre CCB Filter sans DAW, en fait des captures PNG et verifie que
// l'interface s'ouvre, se rouvre et retrouve sa taille apres rechargement.
//   CCBTapeSnapshot <dossier>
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
        return ccbtest::stateFixtureMain<CCBFilterProcessor> (argc, argv);

    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    int failures = 0;

    auto proc = std::make_unique<CCBFilterProcessor>();
    proc->prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;

    // Capture "par defaut", puis un reglage colore avec du bruit dans l'analyseur
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
        save (*ed, dir.getChildFile ("ccb_filter_defaut.png"), 1.0f);
    }

    auto set = [&] (const char* id, float v) { auto* p = proc->getState().getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    using IDs = ccb::FilterProcessor::IDs;
    set (IDs::hpFreq, 90.0f);   set (IDs::hpRes, 30.0f);  set (IDs::hpSlope, 18.0f);
    set (IDs::lpFreq, 2600.0f); set (IDs::lpRes, 55.0f);  set (IDs::lpSlope, 27.0f);
    set (IDs::drive, 45.0f);    set (IDs::spread, 25.0f); set (IDs::drift, 30.0f);

    juce::Random rng (7);
    auto feed = [&] (int blocks)
    {
        for (int i = 0; i < blocks; ++i)
        {
            for (int c = 0; c < 2; ++c)
                for (int k = 0; k < 512; ++k)
                    buf.setSample (c, k, 0.3f * (rng.nextFloat() * 2.0f - 1.0f));
            proc->processBlock (buf, midi);
        }
    };
    feed (40);

    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
        std::function<ccb::CCBFilterDisplay* (juce::Component&)> find = [&] (juce::Component& c) -> ccb::CCBFilterDisplay*
        {
            if (auto* d = dynamic_cast<ccb::CCBFilterDisplay*> (&c)) return d;
            for (auto* ch : c.getChildren()) if (auto* d = find (*ch)) return d;
            return nullptr;
        };
        auto* display = find (*ed);
        const bool found = display != nullptr;
        std::printf ("[%s] affichage de courbe present\n", found ? "OK " : "ECHEC");
        failures += found ? 0 : 1;
        for (int i = 0; i < 12 && display != nullptr; ++i) { feed (3); display->pollNow(); }
        save (*ed, dir.getChildFile ("ccb_filter_1100x720.png"), 2.0f);
        ed->setSize (1540, 1008);
        save (*ed, dir.getChildFile ("ccb_filter_1540x1008.png"), 1.0f);
        std::printf ("taille apres agrandissement : %d x %d\n", ed->getWidth(), ed->getHeight());
    }

    // Sauvegarde, nouvelle instance, rechargement : la taille doit revenir
    juce::MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<CCBFilterProcessor>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor());
        const bool ok = ed->getWidth() == 1540 && ed->getHeight() == 1008;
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
