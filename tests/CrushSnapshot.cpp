// Ouvre CCB Crush sans DAW, fait passer un signal (pour l'oscilloscope), fait des
// captures PNG a plusieurs reglages, et verifie que l'interface s'ouvre, se rouvre
// et retrouve sa taille et l'etat du tiroir apres rechargement.
//   CCBCrushSnapshot <dossier>
#include "StateFixture.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <chrono>
#include <cstdio>

static bool save (juce::Component& c, const juce::File& f, float scale)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    f.deleteFile();
    juce::FileOutputStream out (f);
    return juce::PNGImageFormat().writeImageToStream (img, out);
}

/** Un synthe "trop propre" : dent de scie douce + sinus, pour animer l'oscilloscope. */
static void feed (CCBCrushProcessor& p, int blocks)
{
    static double t = 0.0;
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    for (int b = 0; b < blocks; ++b)
    {
        for (int i = 0; i < 512; ++i, t += 1.0 / 48000.0)
        {
            const double ph = std::fmod (t * 110.0, 1.0);
            const float v = (float) (0.35 * std::sin (juce::MathConstants<double>::twoPi * 110.0 * t)
                                   + 0.18 * (2.0 * ph - 1.0) + 0.1 * std::sin (juce::MathConstants<double>::twoPi * 330.0 * t));
            buf.setSample (0, i, v);
            buf.setSample (1, i, v);
        }
        p.processBlock (buf, midi);
    }
}

int main (int argc, char** argv)
{
    if (argc > 1 && juce::String (argv[1]) == "--etat")
        return ccbtest::stateFixtureMain<CCBCrushProcessor> (argc, argv);

    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    int failures = 0;

    auto proc = std::make_unique<CCBCrushProcessor>();
    proc->prepareToPlay (48000.0, 512);
    auto& st = proc->getState();
    auto set = [&] (const char* id, float v) { auto* p = st.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    using IDs = ccb::CrushProcessor::IDs;

    struct Shot { const char* name; float bits, rate, jitter, wander, alias; int mode; bool drawer; };
    const Shot shots[] = {
        { "ccb_crush_defaut",      12.0f, 22000.0f, 0.0f,  0.0f,  50.0f, 0, false },
        { "ccb_crush_patine",      12.0f, 26000.0f, 10.0f, 20.0f, 20.0f, 2, false },
        { "ccb_crush_escalier",     6.0f,  3000.0f, 0.0f,  0.0f, 100.0f, 0, false },
        { "ccb_crush_destruction",  2.6f,   700.0f, 70.0f, 60.0f, 100.0f, 1, false },
        { "ccb_crush_tiroir",       8.4f, 11200.0f, 25.0f, 40.0f,  60.0f, 0, true  },
    };

    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
        auto& ce = dynamic_cast<CCBCrushEditor&> (*ed);
        for (const auto& s : shots)
        {
            set (IDs::bits, s.bits); set (IDs::rate, s.rate); set (IDs::jitter, s.jitter);
            set (IDs::wander, s.wander); set (IDs::alias, s.alias); set (IDs::mode, (float) s.mode);
            ce.setDrawerOpen (s.drawer);
            feed (*proc, 200);
            ce.refreshPad();
            save (*ed, dir.getChildFile (juce::String (s.name) + ".png"), 1.0f);
        }

        // Cout du rendu du pad (ecran le plus degrade)
        set (IDs::bits, 2.0f); set (IDs::rate, 600.0f); set (IDs::jitter, 100.0f);
        feed (*proc, 20);
        auto img = juce::Image (juce::Image::ARGB, ed->getWidth(), ed->getHeight(), true);
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 30; ++i)
        {
            feed (*proc, 3);
            ce.refreshPad();
            juce::Graphics g (img);
            ed->paintEntireComponent (g, true);
        }
        const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / 30.0;
        std::printf ("rendu complet de l'interface : %.1f ms par image (logiciel, sans GPU)\n", ms);

        // Le pad seul (c'est lui qui est rafraichi 40 fois par seconde)
        std::function<ccb::CCBCrushPad* (juce::Component&)> findPad = [&] (juce::Component& c) -> ccb::CCBCrushPad*
        {
            if (auto* p = dynamic_cast<ccb::CCBCrushPad*> (&c)) return p;
            for (auto* ch : c.getChildren()) if (auto* p = findPad (*ch)) return p;
            return nullptr;
        };
        if (auto* pad = findPad (*ed))
            for (int cfg = 0; cfg < 2; ++cfg)
            {
                if (cfg == 1) { set (IDs::bits, 12.0f); set (IDs::rate, 22000.0f); set (IDs::jitter, 0.0f); }
                feed (*proc, 10);
                juce::Image pimg (juce::Image::ARGB, pad->getWidth(), pad->getHeight(), true);
                const auto t1 = std::chrono::steady_clock::now();
                for (int i = 0; i < 30; ++i)
                {
                    feed (*proc, 3);
                    pad->refreshNow();
                    juce::Graphics g (pimg);
                    pad->paintEntireComponent (g, true);
                }
                const double pms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t1).count() / 30.0;
                std::printf ("pad seul (%s) : %.1f ms par image -> %.0f %% du fil d'interface a 30 images/s\n",
                             cfg == 0 ? "ecran detruit" : "reglage par defaut", pms, pms * 30.0 / 10.0);
            }

        ed->setSize (1560, 1140);
        set (IDs::bits, 8.4f); set (IDs::rate, 11200.0f); set (IDs::jitter, 0.0f);
        ce.setDrawerOpen (true);
        feed (*proc, 60);
        ce.refreshPad();
        save (*ed, dir.getChildFile ("ccb_crush_1560x1140.png"), 1.0f);
        std::printf ("taille apres agrandissement : %d x %d\n", ed->getWidth(), ed->getHeight());
    }

    // Sauvegarde, nouvelle instance, rechargement : taille, tiroir et reglages reviennent
    juce::MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<CCBCrushProcessor>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor());
        const bool ok = ed->getWidth() == 1560 && ed->getHeight() == 1140;
        std::printf ("[%s] taille retrouvee apres rechargement : %d x %d\n", ok ? "OK " : "ECHEC", ed->getWidth(), ed->getHeight());
        failures += ok ? 0 : 1;
        const bool okDrawer = proc2->drawerOpen.load();
        std::printf ("[%s] tiroir retrouve ouvert apres rechargement\n", okDrawer ? "OK " : "ECHEC");
        failures += okDrawer ? 0 : 1;
        const float b = proc2->getState().getRawParameterValue (IDs::bits)->load();
        const float r = proc2->getState().getRawParameterValue (IDs::rate)->load();
        const bool okParams = std::abs (b - 8.4f) < 0.01f && std::abs (r - 11200.0f) < 5.0f;
        std::printf ("[%s] reglages retrouves (%.2f bit, %.0f Hz)\n", okParams ? "OK " : "ECHEC", b, r);
        failures += okParams ? 0 : 1;
    }
    for (int i = 0; i < 5; ++i) { std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor()); }
    std::printf ("[OK ] interface ouverte et refermee 5 fois\n");

    const char junk[] = "pas un etat valide";
    proc2->setStateInformation (junk, (int) sizeof (junk));
    std::printf ("[OK ] etat corrompu ignore sans plantage\n");
    return failures;
}
