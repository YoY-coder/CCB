// Ouvre un plugin CCB sans DAW, en fait des captures PNG et verifie que
// l'interface s'ouvre, se rouvre et retrouve sa taille apres rechargement.
//   CCB<Nom>Snapshot <dossier>
// Le plugin est choisi a la compilation (tests/CMakeLists.txt) :
//   CCB_SNAP_PROCESSOR = classe du processeur, CCB_SNAP_PREFIX = debut des noms de fichiers.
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
