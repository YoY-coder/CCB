#pragma once

#include "Pattern.h"
#include <functional>
#include <vector>

namespace shaper
{

/** Les 8 patterns d'une instance (slots), avec annuler / retablir par slot
    et les presse-papiers (pas copies, slot copie).

    Fil de l'interface uniquement. Chaque modification validee (commit) est
    transmise au moteur audio par onChanged. */
class PatternStore
{
public:
    PatternStore();

    const Pattern& get (int slot) const noexcept { return patterns[(size_t) clampSlot (slot)]; }
    const std::array<Pattern, numSlots>& all() const noexcept { return patterns; }

    /** Debut d'un geste d'edition : memorise l'etat pour Annuler. */
    void beginEdit (int slot);
    /** Acces en ecriture (apres beginEdit), puis commit(). */
    Pattern& edit (int slot) noexcept { return patterns[(size_t) clampSlot (slot)]; }
    /** Valide : nettoie, transmet au moteur. Un geste sans changement reel n'est pas garde dans l'historique. */
    void commit (int slot);

    /** Remplace un slot entier (preset, generation, coller...), annulable. */
    void set (int slot, const Pattern& p);

    bool canUndo (int slot) const noexcept { return ! history[(size_t) clampSlot (slot)].undo.empty(); }
    bool canRedo (int slot) const noexcept { return ! history[(size_t) clampSlot (slot)].redo.empty(); }
    void undo (int slot);
    void redo (int slot);

    // Presse-papiers
    std::vector<Step> stepClipboard;
    Pattern slotClipboard;
    bool hasSlotClipboard = false;

    juce::ValueTree toTree() const;
    void fromTree (const juce::ValueTree&);

    /** Incremente a chaque changement (l'interface s'en sert pour se redessiner). */
    int getVersion() const noexcept { return version; }

    std::function<void (const std::array<Pattern, numSlots>&)> onChanged;

    static constexpr int maxHistory = 100;

private:
    static int clampSlot (int s) noexcept { return juce::jlimit (0, numSlots - 1, s); }
    void changed();

    struct History
    {
        std::vector<Pattern> undo, redo;
        Pattern pending;
        bool hasPending = false, recorded = false;
    };

    std::array<Pattern, numSlots> patterns;
    std::array<History, numSlots> history;
    int version = 0;
};

} // namespace shaper
