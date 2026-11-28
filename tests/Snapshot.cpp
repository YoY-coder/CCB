// Verification de l'interface d'un plugin CCB, sans DAW.
//
//   CCB<Nom>Snapshot <dossier>
//
// - captures PNG : taille par defaut (x2), tiroir ouvert, taille minimale, taille maximale ;
// - aucune superposition d'elements, tout reste dans la fenetre, a chaque taille,
//   tiroir ferme et ouvert ;
// - TOUS les parametres sont accessibles depuis l'interface ;
// - 6 potards maximum en facade ;
// - valeurs neon : saisie au clavier ; icones de mode : clic ;
// - la taille de la fenetre est retrouvee apres rechargement (et une taille
//   sauvegardee par une ancienne version, avec un autre ratio, est convertie).
//
// Le plugin est choisi a la compilation (tests/CMakeLists.txt) :
//   CCB_SNAP_PROCESSOR = classe du processeur, CCB_SNAP_PREFIX = debut des noms de fichiers.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ui/CCBModuleLayout.h"
#include "ui/CCBValueReadout.h"
#include "ui/CCBModeIcons.h"
#include "ui/CCBInteractiveScreen.h"
#include <cstdio>
#include <set>

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
    if (! ok) ++failures;
}

bool save (juce::Component& c, const juce::File& f, float scale)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    f.deleteFile();
    juce::FileOutputStream out (f);
    return juce::PNGImageFormat().writeImageToStream (img, out);
}

void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

juce::String describe (juce::Component& c)
{
    juce::String n = typeid (c).name();
    if (auto* b = dynamic_cast<juce::Button*> (&c)) n << " '" << b->getButtonText() << "'";
    const auto params = c.getProperties()["ccbParams"].toString();
    if (params.isNotEmpty()) n << " [" << params << "]";
    return n;
}

bool isOverlay (juce::Component& c) { return (bool) c.getProperties().getWithDefault ("ccbOverlay", false); }

/** Recherche recursive : chevauchements entre freres et debordements du parent. */
void checkLayout (juce::Component& parent, juce::StringArray& problems)
{
    // Un controle visible relie a un parametre doit avoir une taille (sinon il est invisible a l'ecran)
    for (auto* c : parent.getChildren())
        if (c->isVisible() && c->getProperties().contains ("ccbParams") && (c->getWidth() < 4 || c->getHeight() < 4))
            problems.add (describe (*c) + " a une taille nulle dans " + describe (parent));

    std::vector<juce::Component*> kids;
    for (auto* c : parent.getChildren())
        if (c->isVisible() && ! isOverlay (*c) && c->getWidth() > 0 && c->getHeight() > 0
            && dynamic_cast<juce::TextEditor*> (c) == nullptr
            && dynamic_cast<juce::ScrollBar*> (c) == nullptr)
            kids.push_back (c);

    for (auto* c : kids)
        if (! parent.getLocalBounds().expanded (1).contains (c->getBounds()))
            problems.add (describe (*c) + " deborde de " + describe (parent) + " " + c->getBounds().toString());

    for (size_t i = 0; i < kids.size(); ++i)
        for (size_t j = i + 1; j < kids.size(); ++j)
        {
            const auto inter = kids[i]->getBounds().getIntersection (kids[j]->getBounds());
            if (inter.getWidth() > 1 && inter.getHeight() > 1)
                problems.add (describe (*kids[i]) + " chevauche " + describe (*kids[j]));
        }

    for (auto* c : parent.getChildren())
        if (c->isVisible())
            checkLayout (*c, problems);
}

void collectParams (juce::Component& c, std::set<juce::String>& ids)
{
    juce::StringArray list;
    list.addTokens (c.getProperties()["ccbParams"].toString(), ",", "");
    for (auto& s : list) if (s.isNotEmpty()) ids.insert (s);
    for (auto* k : c.getChildren()) collectParams (*k, ids);
}

template <typename T>
void findAll (juce::Component& c, std::vector<T*>& out)
{
    if (auto* t = dynamic_cast<T*> (&c)) out.push_back (t);
    for (auto* k : c.getChildren()) findAll (*k, out);
}

/** Evenement souris synthetique (position locale au composant). */
juce::MouseEvent mouseAt (juce::Component& c, juce::Point<float> pos, juce::Point<float> downPos, bool shift, bool dragged)
{
    auto src = juce::Desktop::getInstance().getMainMouseSource();
    const auto mods = juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier | (shift ? juce::ModifierKeys::shiftModifier : 0));
    return juce::MouseEvent (src, pos, mods, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &c, &c, juce::Time::getCurrentTime(),
                             downPos, juce::Time::getCurrentTime(), 1, dragged);
}

/** Glisse de `delta` (en plusieurs pas) et renvoie la plus grande variation
    (normalisee) parmi les parametres pilotes par ce composant. */
float dragAndMeasure (juce::Component& c, juce::AudioProcessorValueTreeState& state, juce::Point<float> start,
                      juce::Point<float> delta, bool shift)
{
    juce::StringArray ids;
    ids.addTokens (c.getProperties()["ccbParams"].toString(), ",", "");
    std::vector<float> before;
    for (auto& id : ids) before.push_back (state.getParameter (id) != nullptr ? state.getParameter (id)->getValue() : 0.0f);

    c.mouseDown (mouseAt (c, start, start, shift, false));
    for (int k = 1; k <= 8; ++k)
        c.mouseDrag (mouseAt (c, start + delta * ((float) k / 8.0f), start, shift, true));
    c.mouseUp (mouseAt (c, start + delta, start, shift, true));

    float change = 0.0f;
    for (int i = 0; i < ids.size(); ++i)
        if (auto* p = state.getParameter (ids[i]))
        {
            change = juce::jmax (change, std::abs (p->getValue() - before[(size_t) i]));
            p->setValueNotifyingHost (before[(size_t) i]);
        }
    return change;
}

/** Un synthe simple avec des silences : les ecrans ont quelque chose a montrer. */
void feed (juce::AudioProcessor& proc, int blocks, double& t)
{
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    for (int b = 0; b < blocks; ++b)
    {
        for (int i = 0; i < 512; ++i, t += 1.0 / 48000.0)
        {
            const double tb = std::fmod (t, 1.2);
            const float env = tb < 0.7 ? (float) std::exp (-tb * 2.5) : 0.0f;
            double v = 0.0;
            for (int h = 1; h < 8; ++h) v += std::sin (juce::MathConstants<double>::twoPi * 110.0 * h * t) / h;
            buf.setSample (0, i, 0.45f * env * (float) v);
            buf.setSample (1, i, 0.45f * env * (float) v);
        }
        proc.processBlock (buf, midi);
    }
}

void checkAtSize (juce::AudioProcessorEditor& ed, ccb::CCBModuleLayout& panel, int w, int h, const juce::String& label)
{
    ed.setSize (w, h);
    const float ratio = (float) ed.getWidth() / (float) ed.getHeight();
    const float expected = (float) ccb::CCBModuleLayout::baseWidth / (float) ccb::CCBModuleLayout::baseHeight;
    const auto shown = panel.getBoundsInParent().toFloat();   // tient deja compte de la mise a l'echelle
    const bool fits = std::abs (shown.getRight() - (float) ed.getWidth()) < 1.5f && std::abs (shown.getBottom() - (float) ed.getHeight()) < 1.5f;
    check (std::abs (ratio - expected) < 0.01f && fits,
           label + " : " + juce::String (ed.getWidth()) + " x " + juce::String (ed.getHeight())
               + ", ratio fixe, panneau mis a l'echelle sur toute la fenetre");

    for (bool open : { false, true })
    {
        panel.drawer.setOpen (open, false);
        juce::StringArray problems;
        checkLayout (panel, problems);
        check (problems.isEmpty(), label + (open ? ", tiroir ouvert" : ", tiroir ferme") + " : aucun chevauchement ni debordement"
                                       + (problems.isEmpty() ? juce::String() : "\n      " + problems.joinIntoString ("\n      ")));
    }
    panel.drawer.setOpen (false, false);
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    const juce::String prefix (CCB_SNAP_PREFIX);
    std::printf ("Interface de %s\n", JucePlugin_Name);

    auto proc = std::make_unique<CCB_SNAP_PROCESSOR>();
    proc->prepareToPlay (48000.0, 512);
    double t = 0.0;
    feed (*proc, 20, t);

    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
        auto* host = dynamic_cast<ccb::CCBPluginEditor*> (ed.get());
        auto* panel = host != nullptr ? dynamic_cast<ccb::CCBModuleLayout*> (&host->getPanel()) : nullptr;
        check (panel != nullptr, "l'editeur affiche un panneau de module (CCBModuleLayout)");
        if (panel == nullptr) return 1;
        ed->setVisible (true);

        // Faire vivre l'ecran avec le son (~2 s)
        for (int k = 0; k < 60; ++k) { feed (*proc, 3, t); pump (16); }

        const int bw = ccb::CCBModuleLayout::baseWidth, bh = ccb::CCBModuleLayout::baseHeight;
        check (ed->getWidth() == bw && ed->getHeight() == bh,
               "taille par defaut commune a la suite : " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
        save (*ed, dir.getChildFile (prefix + "_defaut.png"), 2.0f);

        panel->drawer.setOpen (true, false);
        pump (50);
        save (*ed, dir.getChildFile (prefix + "_tiroir.png"), 1.0f);
        panel->drawer.setOpen (false, false);

        // Panneaux flottants (ex. reglages detailles d'un slot de CCB Noise)
        {
            std::vector<juce::Component*> all;
            findAll (*panel, all);
            int n = 0;
            for (auto* c : all)
                if ((bool) c->getProperties().getWithDefault ("ccbPopup", false))
                {
                    c->setVisible (true);
                    c->toFront (false);
                    juce::StringArray problems;
                    checkLayout (*c, problems);
                    check (problems.isEmpty(), "panneau flottant " + juce::String (++n) + " : aucun chevauchement"
                                                   + (problems.isEmpty() ? juce::String() : "\n      " + problems.joinIntoString ("\n      ")));
                    pump (30);
                    save (*ed, dir.getChildFile (prefix + "_flottant" + juce::String (n) + ".png"), 1.0f);
                    c->setVisible (false);
                }
        }

        // Philosophie : 6 potards max en facade, tiroir ferme par defaut
        check (panel->knobRow.getNumKnobs() >= 1 && panel->knobRow.getNumKnobs() <= 6,
               juce::String (panel->knobRow.getNumKnobs()) + " potards en facade (6 maximum)");

        // Tous les parametres sont accessibles (facade, ecran ou tiroir)
        {
            std::set<juce::String> reachable;
            collectParams (*panel, reachable);
            juce::StringArray missing;
            for (auto* p : proc->getParameters())
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                    if (reachable.count (rp->getParameterID()) == 0)
                        missing.add (rp->getParameterID());
            check (missing.isEmpty(), juce::String (proc->getParameters().size()) + " parametres, tous accessibles depuis l'interface"
                                          + (missing.isEmpty() ? juce::String() : " (manquent : " + missing.joinIntoString (", ") + ")"));
        }

        // Valeurs neon : on tape une valeur au clavier
        {
            std::vector<ccb::CCBValueReadout*> readouts;
            findAll (*panel, readouts);
            bool ok = ! readouts.empty();
            for (auto* r : readouts)
            {
                auto* p = proc->getState().getParameter (r->getProperties()["ccbParams"].toString().upToFirstOccurrenceOf (",", false, false));
                if (p == nullptr) { ok = false; continue; }
                const float before = p->getValue();
                const float target = p->convertTo0to1 (p->convertFrom0to1 (0.3f));
                r->beginEditing();
                auto editors = std::vector<juce::TextEditor*>();
                findAll (*r, editors);
                if (editors.empty()) { ok = false; continue; }
                editors[0]->setText (p->getText (target, 32), false);
                editors[0]->keyPressed (juce::KeyPress (juce::KeyPress::returnKey));
                pump (30);   // JUCE valide la saisie de facon asynchrone
                ok &= std::abs (p->getValue() - target) < 0.02f;
                p->setValueNotifyingHost (before);
            }
            check (ok, juce::String ((int) readouts.size()) + " valeurs neon : saisie au clavier prise en compte");
        }

        // Icones de mode : un clic change le parametre
        {
            std::vector<ccb::CCBModeIcons*> icons;
            findAll (*panel, icons);
            bool ok = true;
            for (auto* ic : icons)
            {
                auto* p = proc->getState().getParameter (ic->getProperties()["ccbParams"].toString());
                if (p == nullptr) { ok = false; continue; }
                const float before = p->getValue();
                ic->choose (p->isBoolean() ? 0 : (ic->getSelected() + 1) % ic->getNumIcons());
                ok &= ! juce::exactlyEqual (p->getValue(), before);
                p->setValueNotifyingHost (before);
            }
            check (ok, juce::String ((int) icons.size()) + " groupes d'icones de mode : le clic change le parametre");
        }

        // L'ecran est un controle : glisser change ses parametres, Shift = reglage fin
        {
            std::vector<ccb::CCBInteractiveScreen*> screens;
            findAll (*panel, screens);
            for (auto* sc : screens)
            {
                if (sc->getProperties()["ccbParams"].toString().isEmpty()) continue;
                const auto c = sc->getLocalBounds().toFloat().getCentre().translated (sc->getWidth() * 0.1f, 0.0f);
                float normal = 0.0f, fine = 0.0f;
                for (auto d : { juce::Point<float> (60.0f, 0.0f), juce::Point<float> (0.0f, -60.0f) })
                {
                    normal = juce::jmax (normal, dragAndMeasure (*sc, proc->getState(), c, d, false));
                    fine   = juce::jmax (fine,   dragAndMeasure (*sc, proc->getState(), c, d, true));
                }
                check (normal > 0.02f && fine > 0.0f && fine < normal * 0.5f,
                       "ecran : glisser regle ses parametres (" + juce::String (normal, 3) + "), Shift = plus fin ("
                           + juce::String (fine, 3) + ")");
            }
        }
        // Autres elements a glisser (cartes de slot, ligne de seuil...) : vertical, Shift = fin
        {
            std::vector<juce::Component*> all;
            findAll (*panel, all);
            for (auto* c : all)
                if ((bool) c->getProperties().getWithDefault ("ccbDraggable", false))
                {
                    const auto ctr = c->getLocalBounds().toFloat().getCentre();
                    const float normal = dragAndMeasure (*c, proc->getState(), ctr, { 0.0f, -40.0f }, false);
                    const float fine   = dragAndMeasure (*c, proc->getState(), ctr, { 0.0f, -40.0f }, true);
                    check (normal > 0.02f && fine > 0.0f && fine < normal * 0.6f,
                           describe (*c).fromLastOccurrenceOf ("::", false, false) + " : glisser " + juce::String (normal, 3)
                               + ", Shift = plus fin (" + juce::String (fine, 3) + ")");
                }
        }

        // Potards : Shift + glisser = reglage fin
        {
            auto& k = *dynamic_cast<ccb::CCBKnob*> (panel->knobRow.getChildComponent (0));
            const auto c = k.slider.getLocalBounds().toFloat().getCentre();
            k.slider.getProperties().set ("ccbParams", k.getProperties()["ccbParams"]);
            const float normal = dragAndMeasure (k.slider, proc->getState(), c, { 0.0f, -60.0f }, false);
            const float fine   = dragAndMeasure (k.slider, proc->getState(), c, { 0.0f, -60.0f }, true);
            k.slider.getProperties().remove ("ccbParams");
            check (normal > 0.05f && fine > 0.0f && fine < normal * 0.3f,
                   "potard : glisser " + juce::String (normal, 3) + ", Shift + glisser " + juce::String (fine, 3) + " (reglage fin)");
        }

        // Taille minimale, par defaut, maximale
        checkAtSize (*ed, *panel, juce::roundToInt (bw * ccb::CCBPluginEditor::minScale), juce::roundToInt (bh * ccb::CCBPluginEditor::minScale), "taille minimale");
        save (*ed, dir.getChildFile (prefix + "_min.png"), 1.0f);
        checkAtSize (*ed, *panel, bw, bh, "taille par defaut");
        checkAtSize (*ed, *panel, juce::roundToInt (bw * ccb::CCBPluginEditor::maxScale), juce::roundToInt (bh * ccb::CCBPluginEditor::maxScale), "taille maximale");
        save (*ed, dir.getChildFile (prefix + "_max.png"), 0.5f);

        // Taille intermediaire, gardee pour le test de rechargement
        ed->setSize (1400, 924);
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
    {
        juce::MemoryBlock state;
        proc->getStateInformation (state);
        auto proc2 = std::make_unique<CCB_SNAP_PROCESSOR>();
        proc2->setStateInformation (state.getData(), (int) state.getSize());
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor());
        check (ed->getWidth() == 1400 && ed->getHeight() == 924,
               "taille retrouvee apres rechargement : " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
    }

    // Projet sauvegarde par l'ancienne interface (autre ratio) : converti proprement
    {
        auto proc3 = std::make_unique<CCB_SNAP_PROCESSOR>();
        juce::MemoryBlock state;
        proc3->getStateInformation (state);
        auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        xml->setAttribute ("uiWidth", 1400);
        xml->setAttribute ("uiHeight", 840);
        juce::MemoryBlock old;
        juce::AudioProcessor::copyXmlToBinary (*xml, old);
        proc3->setStateInformation (old.getData(), (int) old.getSize());
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc3->createEditor());
        check (ed->getWidth() == 1400 && ed->getHeight() == 924,
               "ancienne taille 1400 x 840 convertie au nouveau ratio : " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
    }

    // Rouvrir plusieurs fois, etat corrompu
    {
        auto proc4 = std::make_unique<CCB_SNAP_PROCESSOR>();
        for (int i = 0; i < 5; ++i) { std::unique_ptr<juce::AudioProcessorEditor> ed (proc4->createEditor()); }
        const char junk[] = "pas un etat valide";
        proc4->setStateInformation (junk, (int) sizeof (junk));
        check (true, "interface ouverte et refermee 5 fois, etat corrompu ignore sans plantage");
    }

    std::printf ("%s\n", failures == 0 ? "INTERFACE OK" : "DES VERIFICATIONS ECHOUENT");
    return failures == 0 ? 0 : 1;
}
