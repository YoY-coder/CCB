// Ouvre CCB Shaper sans DAW, verifie la mise en page et fait des captures PNG :
// taille de base (x2), tiroir ouvert, chaque style du generateur, presets,
// grille triolet, tailles minimale / maximale, reouverture et taille retrouvee.
//
//   ShaperSnapshot <dossier>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ui/ShaperPanel.h"
#include "core/FactoryBank.h"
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

/** Tete de lecture factice : 120 BPM, lecture en cours. */
struct FakeHead : public juce::AudioPlayHead
{
    double ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setIsPlaying (true);
        p.setBpm (120.0);
        p.setPpqPosition (ppq);
        return p;
    }
};

/** Accords en dents de scie avec une basse qui pulse. */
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
            for (int c = 0; c < b.getNumChannels(); ++c)
                b.setSample (c, i, (float) (0.45 * env * v));
            t += 1.0 / fs;
        }
    }
};
}

/** Gestes souris simules sur la grille (slot 3, vide au depart). */
void testGestures (CCBShaperProcessor& proc, shaper::GridView& grid)
{
    using namespace shaper;
    proc.setActiveSlot (2);
    auto& store = proc.getStore();
    store.set (2, FactoryBank::defaultForSlot (7));
    const auto b = grid.getLocalBounds().toFloat();
    auto plot = b.withTrimmedBottom ((float) GridView::stripHeight + 4.0f).reduced (1.0f, 8.0f);
    const float sw = plot.getWidth() / 16.0f;
    auto at = [&] (float step, float level) { return juce::Point<float> (plot.getX() + step * sw, plot.getBottom() - level * plot.getHeight()); };
    auto src = juce::Desktop::getInstance().getMainMouseSource();
    auto ev = [&] (juce::Point<float> p, juce::ModifierKeys m, juce::Point<float> down, bool dragged)
    {
        const auto now = juce::Time::getCurrentTime();
        return juce::MouseEvent (src, p, m, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &grid, &grid, now, down, now, 1, dragged);
    };
    auto gesture = [&] (std::vector<juce::Point<float>> path, int extraMods)
    {
        const juce::ModifierKeys m (juce::ModifierKeys::leftButtonModifier | extraMods);
        grid.mouseDown (ev (path.front(), m, path.front(), false));
        for (size_t i = 1; i < path.size(); ++i) grid.mouseDrag (ev (path[i], m, path.front(), true));
        grid.mouseUp (ev (path.back(), juce::ModifierKeys (extraMods), path.front(), path.size() > 1));
    };
    auto stepOf = [&] (int i) -> const Step& { return store.get (2).steps[(size_t) i]; };

    gesture ({ at (0.5f, 0.5f) }, 0);
    check (stepOf (0).points.size() == 3 && std::abs (stepOf (0).evaluate (0.5f) - 0.5f) < 1e-4f, "clic : ajoute un point snappe (50 %)");

    gesture ({ at (2.5f, 0.26f), at (3.5f, 0.26f), at (4.5f, 0.24f), at (5.5f, 0.25f) }, juce::ModifierKeys::shiftModifier);
    bool flat = true;
    for (int i = 2; i <= 5; ++i) flat = flat && std::abs (stepOf (i).evaluate (0.3f) - 0.25f) < 1e-4f && stepOf (i).points.size() == 2;
    check (flat, "Maj + glisser : marches a 25 % sur 4 pas");

    gesture ({ at (6.5f, 1.0f), at (7.5f, 1.0f) }, juce::ModifierKeys::commandModifier);
    check (stepOf (6).evaluate (0.0f) < 0.01f && stepOf (6).evaluate (0.5f) > 0.99f && stepOf (7).evaluate (1.0f) < 0.01f,
           "Ctrl + glisser : triangles");

    gesture ({ at (8.2f, 0.8f), at (9.2f, 0.8f), at (10.2f, 0.8f) }, juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier);
    check (stepOf (9).evaluate (0.0f) > 0.79f && stepOf (9).evaluate (1.0f) < 0.01f, "Ctrl + Maj + glisser vers la droite : rampes descendantes");

    const float before = stepOf (6).evaluate (0.25f);
    gesture ({ at (6.25f, 0.5f), at (6.25f, 0.6f), at (6.25f, 0.8f) }, juce::ModifierKeys::altModifier);
    check (stepOf (6).evaluate (0.25f) > before + 0.05f, "Alt + glisser vers le haut : le segment se bombe");

    const auto beforeUndo = store.get (2);
    store.undo (2);
    check (store.get (2) != beforeUndo && std::abs (stepOf (6).evaluate (0.25f) - before) < 1e-4f, "Annuler : revient avant le dernier geste");
    store.redo (2);

    // Bande du bas : ratchet (ligne du haut) et verrou (ligne du bas)
    const auto strip = b.withTrimmedTop (b.getHeight() - (float) GridView::stripHeight);
    gesture ({ { plot.getX() + 11.5f * sw, strip.getY() + 4.0f } }, 0);
    gesture ({ { plot.getX() + 12.5f * sw, strip.getBottom() - 4.0f } }, 0);
    check (stepOf (11).ratchet == 2 && stepOf (12).locked, "bande : ratchet x2 et verrou au clic");

    // Selection au rectangle puis suppression : pas entierement selectionnes -> silence
    gesture ({ at (1.9f, 0.9f), at (3.0f, 0.5f), at (4.1f, -0.02f) }, 0);
    check (grid.hasSelection(), "glisser dans le vide : selection");
    grid.deleteSelection();
    check (! stepOf (2).isOn() && ! stepOf (3).isOn(), "Suppr : la selection devient silence");

    // Decaler tout le pattern d'un pas
    const auto ref = store.get (2);
    grid.shiftSteps (1);
    check (store.get (2).steps[1] == ref.steps[0] && store.get (2).steps[0] == ref.steps[15], "decaler d'un pas a droite (rotation)");
    grid.mirrorSteps();
    grid.mirrorSteps();
    bool mirrorOk = true;
    for (int i = 0; i < 16; ++i)
        for (float x = 0.05f; x < 1.0f; x += 0.1f)
            mirrorOk = mirrorOk && std::abs (store.get (2).steps[(size_t) i].evaluate (x) - ref.steps[(size_t) ((i + 15) % 16)].evaluate (x)) < 1e-3f;
    check (mirrorOk, "symetriser deux fois : retour a l'identique (courbes comprises)");

    grid.setGridMode (GridMode::triplet);
    check (store.get (2).numSteps == 24 && store.get (2).grid == GridMode::triplet, "passage en triolet : 16 x 1/16 -> 24 x 1/16T (meme duree)");
    store.undo (2);
    check (store.get (2).grid == GridMode::binary && store.get (2).numSteps == 16, "annuler le passage en triolet");
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    constexpr int W = ccb::uiBaseWidth, H = ccb::uiBaseHeight;

    auto proc = std::make_unique<CCBShaperProcessor>();
    FakeHead head;
    proc->setPlayHead (&head);
    const double fs = 48000.0;
    const int bs = 512;
    proc->setRateAndBufferSizeDetails (fs, bs);
    proc->prepareToPlay (fs, bs);
    juce::AudioBuffer<float> buf (2, bs);
    juce::MidiBuffer midi;
    Player player;
    auto feed = [&] (int blocks)
    {
        for (int i = 0; i < blocks; ++i)
        {
            player.fill (buf, fs);
            proc->processBlock (buf, midi);
            head.ppq += bs / fs * 2.0;
        }
    };
    feed (200);   // plus d'une mesure : l'audio en fond est rempli

    {
        auto ed = std::make_unique<CCBShaperEditor> (*proc);
        auto& panel = dynamic_cast<shaper::ShaperPanel&> (ed->getPanel());
        auto animate = [&] (int frames) { for (int i = 0; i < frames; ++i) { feed (3); ed->step (1.0f / 30.0f); } };

        check (ed->getWidth() == W && ed->getHeight() == H, "taille par defaut");
        const auto problems = panel.findLayoutProblems();
        for (const auto& p : problems) std::printf ("    - %s\n", p.toRawUTF8());
        check (problems.isEmpty(), "mise en page sans chevauchement");

        animate (20);
        save (*ed, dir.getChildFile ("shaper_1000x600.png"), 2.0f);

        panel.setDrawerOpenImmediately (true);
        animate (2);
        save (*ed, dir.getChildFile ("shaper_tiroir.png"), 1.0f);
        panel.setDrawerOpenImmediately (false);

        // Chaque style du generateur (slot 2)
        proc->setActiveSlot (1);
        auto* style = proc->getState().getParameter (CCBShaperProcessor::IDs::style);
        for (int s = 0; s < shaper::Generator::numStyles; ++s)
        {
            style->setValueNotifyingHost (style->convertTo0to1 ((float) s));
            panel.randomize();
            animate (6);
            save (*ed, dir.getChildFile ("shaper_style" + juce::String (s) + "_"
                                         + shaper::Generator::styleNames()[s].toLowerCase() + ".png"), 1.0f);
        }

        // Quelques presets, dont triolet et ratchets
        for (auto name : { "Trance gate classique", "Gate triolet", "Stutter fin de mesure", "Glitch 1", "Souffle 1 mesure" })
            for (const auto& e : shaper::FactoryBank::entries())
                if (e.name == juce::String::fromUTF8 (name))
                {
                    proc->getStore().set (1, e.pattern);
                    animate (6);
                    save (*ed, dir.getChildFile ("shaper_preset_" + e.name.toLowerCase().replaceCharacter (' ', '_') + ".png"), 1.0f);
                }

        testGestures (*proc, panel.screen.grid);
        animate (4);
        save (*ed, dir.getChildFile ("shaper_gestes.png"), 1.0f);

        // Selection + verrous
        panel.screen.grid.selectAll();
        proc->getStore().beginEdit (1);
        proc->getStore().edit (1).steps[2].locked = true;
        proc->getStore().edit (1).steps[3].locked = true;
        proc->getStore().commit (1);
        animate (4);
        save (*ed, dir.getChildFile ("shaper_selection.png"), 1.0f);

        ed->setSize (W * 6 / 10, H * 6 / 10);
        check (ed->getWidth() == W * 6 / 10, "taille minimale");
        animate (2);
        save (*ed, dir.getChildFile ("shaper_min.png"), 1.0f);
        ed->setSize (W * 25 / 10, H * 25 / 10);
        check (ed->getWidth() == W * 25 / 10, "taille maximale");
        animate (2);
        save (*ed, dir.getChildFile ("shaper_max.png"), 0.5f);
        ed->setSize (1400, 840);
    }

    // Reouverture apres rechargement : taille et patterns
    juce::MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<CCBShaperProcessor>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor());
        check (ed->getWidth() == 1400 && ed->getHeight() == 840, "taille retrouvee apres rechargement");
        check (proc2->getStore().get (1).numSteps == proc->getStore().get (1).numSteps && proc2->getActiveSlot() == proc->getActiveSlot(), "patterns recharges");
    }

    proc->setPlayHead (nullptr);
    std::printf ("\n%s\n", failures == 0 ? "Interface OK" : "Interface : ECHECS");
    return failures == 0 ? 0 : 1;
}
