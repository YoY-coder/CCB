#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace ccb
{

/** Direction artistique commune a tous les plugins CCB.
    Etape 1 : emplacement reserve. La DA arrive a l'etape 3. */
class CCBLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CCBLookAndFeel();
};

} // namespace ccb
