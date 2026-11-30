#pragma once

#include "Pattern.h"

namespace shaper
{

/** Banque de patterns fournie d'office, rangee par categorie. */
struct FactoryBank
{
    struct Entry
    {
        juce::String category;
        juce::String name;
        Pattern pattern;
    };

    static const std::vector<Entry>& entries();
    /** Contenu initial des 8 slots d'une nouvelle instance. */
    static Pattern defaultForSlot (int slot);
};

} // namespace shaper
