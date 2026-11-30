#include "PatternStore.h"
#include "FactoryBank.h"

namespace shaper
{

PatternStore::PatternStore()
{
    for (int i = 0; i < numSlots; ++i)
        patterns[(size_t) i] = FactoryBank::defaultForSlot (i);
}

void PatternStore::changed()
{
    ++version;
    if (onChanged)
        onChanged (patterns);
}

void PatternStore::beginEdit (int slot)
{
    auto& h = history[(size_t) clampSlot (slot)];
    h.pending = get (slot);
    h.hasPending = true;
    h.recorded = false;
}

void PatternStore::commit (int slot)
{
    slot = clampSlot (slot);
    auto& p = patterns[(size_t) slot];
    p.numSteps = juce::jlimit (1, maxSteps, p.numSteps);
    for (auto& s : p.steps)
        s.sanitise();

    auto& h = history[(size_t) slot];
    // Un meme geste peut valider plusieurs fois (glisser) : une seule entree d'historique
    if (h.hasPending && ! h.recorded && h.pending != p)
    {
        h.undo.push_back (h.pending);
        if ((int) h.undo.size() > maxHistory)
            h.undo.erase (h.undo.begin());
        h.redo.clear();
        h.recorded = true;
    }
    changed();
}

void PatternStore::set (int slot, const Pattern& np)
{
    beginEdit (slot);
    patterns[(size_t) clampSlot (slot)] = np;
    commit (slot);
    history[(size_t) clampSlot (slot)].hasPending = false;
}

void PatternStore::undo (int slot)
{
    slot = clampSlot (slot);
    auto& h = history[(size_t) slot];
    if (h.undo.empty()) return;
    h.redo.push_back (patterns[(size_t) slot]);
    patterns[(size_t) slot] = h.undo.back();
    h.undo.pop_back();
    h.hasPending = false;
    changed();
}

void PatternStore::redo (int slot)
{
    slot = clampSlot (slot);
    auto& h = history[(size_t) slot];
    if (h.redo.empty()) return;
    h.undo.push_back (patterns[(size_t) slot]);
    patterns[(size_t) slot] = h.redo.back();
    h.redo.pop_back();
    h.hasPending = false;
    changed();
}

juce::ValueTree PatternStore::toTree() const
{
    juce::ValueTree t ("Patterns");
    for (const auto& p : patterns)
        t.appendChild (p.toTree(), nullptr);
    return t;
}

void PatternStore::fromTree (const juce::ValueTree& t)
{
    if (! t.isValid())
        return;
    int i = 0;
    for (const auto& c : t)
        if (i < numSlots && c.hasType ("Pattern"))
            patterns[(size_t) i++] = Pattern::fromTree (c);
    for (auto& h : history)
        h = History();
    changed();
}

} // namespace shaper
