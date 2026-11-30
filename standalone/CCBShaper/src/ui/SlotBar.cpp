#include "SlotBar.h"
#include "PluginProcessor.h"
#include "core/FactoryBank.h"
#include "ui/CCBLookAndFeel.h"

namespace shaper
{

namespace
{
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
    constexpr int labelW = 70;
}

SlotBar::SlotBar (CCBShaperProcessor& p) : proc (p)
{
    setName ("slots");
    for (int i = 0; i < numSlots; ++i)
    {
        auto* b = buttons.add (new SlotButton());
        b->setButtonText (juce::String (i + 1));
        b->setColour (juce::TextButton::buttonOnColourId, ccb::colours::magenta);
        b->setTooltip (fr ("Pattern ") + juce::String (i + 1)
                       + fr (". Le slot actif est automatisable (paramètre « Pattern ») : on change de pattern "
                             "pendant le morceau. Clic droit : copier / coller / vider."));
        b->onClick = [this, i] { proc.setActiveSlot (i); update(); };
        b->onRightClick = [this, i] { showMenu (i); };
        addAndMakeVisible (b);
    }
    update();
}

void SlotBar::update()
{
    const int a = proc.getActiveSlot();
    if (a == shown) return;
    shown = a;
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == a, juce::dontSendNotification);
}

void SlotBar::resized()
{
    auto r = getLocalBounds();
    r.removeFromLeft (labelW);
    const int w = r.getWidth() / numSlots;
    for (auto* b : buttons)
        b->setBounds (r.removeFromLeft (w).reduced (2, 0));
}

void SlotBar::paint (juce::Graphics& g)
{
    g.setFont (ccb::CCBLookAndFeel::titleFont (12.5f));
    g.setColour (ccb::colours::dim);
    g.drawText ("PATTERN", getLocalBounds().removeFromLeft (labelW - 6), juce::Justification::centredRight);
}

void SlotBar::showMenu (int slot)
{
    auto& store = proc.getStore();
    juce::PopupMenu m;
    m.addSectionHeader ("PATTERN " + juce::String (slot + 1));
    m.addItem (1, fr ("Copier"));
    m.addItem (2, fr ("Coller"), store.hasSlotClipboard);
    m.addItem (3, fr ("Vider"));
    juce::Component::SafePointer<SlotBar> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (buttons[slot]), [safe, slot] (int r)
    {
        if (safe == nullptr) return;
        auto& st = safe->proc.getStore();
        if (r == 1) { st.slotClipboard = st.get (slot); st.hasSlotClipboard = true; }
        if (r == 2 && st.hasSlotClipboard) st.set (slot, st.slotClipboard);
        if (r == 3) st.set (slot, FactoryBank::defaultForSlot (numSlots - 1));
    });
}

} // namespace shaper
