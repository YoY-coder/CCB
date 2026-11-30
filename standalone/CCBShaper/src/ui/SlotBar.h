#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "core/Pattern.h"

class CCBShaperProcessor;

namespace shaper
{

/** Les 8 slots de pattern (en-tete). Clic = slot actif (parametre automatisable
    "Pattern" : on change de pattern pendant le morceau). Clic droit = copier,
    coller, vider. */
class SlotBar : public juce::Component
{
public:
    explicit SlotBar (CCBShaperProcessor&);

    void update();
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    struct SlotButton : public juce::TextButton
    {
        std::function<void()> onRightClick;
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick(); return; }
            juce::TextButton::mouseDown (e);
        }
    };

    void showMenu (int slot);

    CCBShaperProcessor& proc;
    juce::OwnedArray<SlotButton> buttons;
    int shown = -1;
};

} // namespace shaper
