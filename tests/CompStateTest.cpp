// Test de rechargement d'etat de CCB Comp.
//
//   CCBCompStateTest                 recharge tests/fixtures/ccb_comp_state_v1.bin (etat
//                                    sauvegarde AVANT la refonte de l'interface) et verifie
//                                    que chaque parametre retrouve exactement sa valeur.
//   CCBCompStateTest --generate <f>  (re)fabrique ce fichier a partir des valeurs connues.
//
// Le fichier de reference ne doit JAMAIS etre regenere apres la refonte : il represente
// un projet Ableton deja enregistre par une version precedente.
#include "PluginProcessor.h"
#include <cstdio>

namespace
{
    using IDs = ccb::CompProcessor::IDs;

    /** Valeurs connues, toutes differentes des valeurs par defaut (unites reelles). */
    const std::pair<const char*, float> knownValues[] = {
        { IDs::mode, 2.0f },          { IDs::threshold, -27.3f }, { IDs::ratio, 8.0f },
        { IDs::allButtons, 1.0f },    { IDs::attack, 0.237f },    { IDs::release, 0.812f },
        { IDs::autoRelease, 1.0f },   { IDs::knee, 11.4f },       { IDs::detect, 63.5f },
        { IDs::scHpf, 142.0f },       { IDs::stereoLink, 37.5f }, { IDs::color, 81.2f },
        { IDs::makeup, 4.6f },        { IDs::autoMakeup, 1.0f },  { IDs::mix, 58.9f },
        { IDs::output, -3.7f },       { IDs::bypass, 1.0f },
        { CCBCompProcessor::rndAmountID, 23.0f }, { CCBCompProcessor::meterSourceID, 2.0f },
    };
    constexpr int knownWidth = 1320, knownHeight = 840;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto here = juce::File (__FILE__).getParentDirectory();
    auto file = here.getChildFile ("fixtures/ccb_comp_state_v1.bin");

    if (argc >= 3 && juce::String (argv[1]) == "--generate")
    {
        CCBCompProcessor p;
        for (auto& [id, v] : knownValues)
        {
            auto* prm = p.getState().getParameter (id);
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
        }
        p.uiWidth = knownWidth;
        p.uiHeight = knownHeight;
        juce::MemoryBlock mb;
        p.getStateInformation (mb);
        file = juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]);
        file.replaceWithData (mb.getData(), mb.getSize());
        std::printf ("etat ecrit : %s (%d octets)\n", file.getFullPathName().toRawUTF8(), (int) mb.getSize());
        return 0;
    }

    int failures = 0;
    juce::MemoryBlock mb;
    if (! file.loadFileAsData (mb) || mb.getSize() == 0)
    {
        std::printf ("[ECHEC] fichier de reference introuvable : %s\n", file.getFullPathName().toRawUTF8());
        return 1;
    }

    CCBCompProcessor p;
    p.setStateInformation (mb.getData(), (int) mb.getSize());
    std::printf ("CCB Comp : rechargement d'un etat sauvegarde avant la refonte\n");
    for (auto& [id, v] : knownValues)
    {
        auto* prm = p.getState().getParameter (id);
        const float expected = prm->convertFrom0to1 (prm->convertTo0to1 (v));   // valeur telle que stockee
        const float got = p.getState().getRawParameterValue (id)->load();
        const bool ok = prm != nullptr && std::abs (got - expected) < 1.0e-4f;
        std::printf ("  [%s] %-18s attendu %9.4f, relu %9.4f\n", ok ? "OK " : "ECHEC", id, expected, got);
        failures += ok ? 0 : 1;
    }
    const bool sizeOk = p.uiWidth.load() == knownWidth && p.uiHeight.load() == knownHeight;
    std::printf ("  [%s] taille de fenetre %d x %d\n", sizeOk ? "OK " : "ECHEC", p.uiWidth.load(), p.uiHeight.load());
    failures += sizeOk ? 0 : 1;

    // Toutes les valeurs relues doivent aussi survivre a un nouvel aller-retour
    juce::MemoryBlock again;
    p.getStateInformation (again);
    CCBCompProcessor q;
    q.setStateInformation (again.getData(), (int) again.getSize());
    bool round = true;
    for (auto* prm : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            round &= std::abs (r->getValue() - q.getState().getParameter (r->paramID)->getValue()) < 1.0e-6f;
    std::printf ("  [%s] aller-retour sauvegarde / rechargement\n", round ? "OK " : "ECHEC");
    failures += round ? 0 : 1;

    std::printf ("%s\n", failures == 0 ? "TOUT PASSE" : "DES TESTS ECHOUENT");
    return failures == 0 ? 0 : 1;
}
