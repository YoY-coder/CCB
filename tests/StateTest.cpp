// Test de rechargement d'etat d'un plugin CCB.
//
//   CCB<Nom>StateTest --write <dossier>   applique des valeurs connues a TOUS les parametres,
//                                         sauvegarde l'etat (comme Ableton) + les valeurs attendues
//   CCB<Nom>StateTest                     recharge l'etat de reference (tests/states/) dans une
//                                         nouvelle instance et verifie chaque parametre
//
// Les fichiers de reference ont ete generes AVANT la refonte de l'interface :
// ils garantissent que les projets existants se rechargent a l'identique.
#include "PluginProcessor.h"
#include <cstdio>
#include <map>

namespace
{
/** Valeur connue, differente du defaut, propre a chaque parametre (deterministe). */
float knownValue (juce::RangedAudioParameter& p, int index)
{
    float v = std::fmod (0.137f + 0.618034f * (float) (index + 1), 1.0f);
    const float def = p.getDefaultValue();
    if (std::abs (v - def) < 0.05f)
        v = std::fmod (v + 0.5f, 1.0f);
    // On passe par la valeur reelle pour tomber sur une valeur legale (crans, choix, booleens)
    float snapped = p.convertTo0to1 (p.convertFrom0to1 (v));
    if (p.isBoolean() && std::abs (snapped - def) < 0.5f)
        snapped = def > 0.5f ? 0.0f : 1.0f;
    return snapped;
}

std::vector<juce::RangedAudioParameter*> rangedParams (juce::AudioProcessor& proc)
{
    std::vector<juce::RangedAudioParameter*> out;
    for (auto* p : proc.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
            out.push_back (r);
    return out;
}
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String prefix (CCB_STATE_PREFIX);

    if (argc >= 3 && juce::String (argv[1]) == "--write")
    {
        const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]);
        dir.createDirectory();
        CCB_STATE_PROCESSOR proc;
        proc.prepareToPlay (48000.0, 512);
        juce::String expected;
        int i = 0;
        for (auto* p : rangedParams (proc))
        {
            p->setValueNotifyingHost (knownValue (*p, i++));
            expected << p->getParameterID() << "=" << juce::String (p->convertFrom0to1 (p->getValue()), 9) << "\n";
        }
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        dir.getChildFile (prefix + "_state_v1.bin").replaceWithData (state.getData(), state.getSize());
        dir.getChildFile (prefix + "_state_v1.txt").replaceWithText (expected);
        std::printf ("%d parametres ecrits dans %s\n", i, dir.getFullPathName().toRawUTF8());
        return 0;
    }

    const juce::File dir (CCB_STATES_DIR);
    juce::MemoryBlock state;
    if (! dir.getChildFile (prefix + "_state_v1.bin").loadFileAsData (state))
    {
        std::printf ("[ECHEC] etat de reference introuvable dans %s\n", dir.getFullPathName().toRawUTF8());
        return 1;
    }
    std::map<juce::String, float> expected;
    juce::StringArray lines;
    lines.addLines (dir.getChildFile (prefix + "_state_v1.txt").loadFileAsString());
    for (auto& l : lines)
        if (l.contains ("="))
            expected[l.upToFirstOccurrenceOf ("=", false, false)] = l.fromFirstOccurrenceOf ("=", false, false).getFloatValue();

    CCB_STATE_PROCESSOR proc;
    proc.prepareToPlay (48000.0, 512);
    proc.setStateInformation (state.getData(), (int) state.getSize());

    int failures = 0, checked = 0;
    for (auto* p : rangedParams (proc))
    {
        const auto id = p->getParameterID();
        auto it = expected.find (id);
        if (it == expected.end())
        {
            std::printf ("  [ECHEC] %s : parametre absent de l'etat de reference (ID nouveau ?)\n", id.toRawUTF8());
            ++failures;
            continue;
        }
        const float got = p->convertFrom0to1 (p->getValue());
        const float tol = 1.0e-5f * juce::jmax (1.0f, std::abs (it->second));
        if (std::abs (got - it->second) > tol)
        {
            std::printf ("  [ECHEC] %s : attendu %.9g, recharge %.9g\n", id.toRawUTF8(), (double) it->second, (double) got);
            ++failures;
        }
        ++checked;
        expected.erase (it);
    }
    for (auto& e : expected)
    {
        std::printf ("  [ECHEC] %s : parametre de l'ancien etat qui n'existe plus\n", e.first.toRawUTF8());
        ++failures;
    }
    std::printf ("[%s] %s : %d parametres recharges a l'identique depuis l'etat d'avant la refonte\n",
                 failures == 0 ? "OK " : "ECHEC", JucePlugin_Name, checked - failures);
    return failures == 0 ? 0 : 1;
}
