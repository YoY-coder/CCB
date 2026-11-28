#include "CCBModeIcons.h"

namespace ccb
{

CCBModeIcons::CCBModeIcons (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                            std::vector<IconSpec> iconList, juce::Colour accentColour)
    : icons (std::move (iconList)), accent (accentColour)
{
    registerParam (*this, paramID);
    auto* p = state.getParameter (paramID);
    jassert (p != nullptr);
    isToggle = p->isBoolean();
    attachment = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v)
    {
        selected = juce::roundToInt (v);
        repaint();
        if (onChange) onChange (selected);
    });
    attachment->sendInitialUpdate();
}

int CCBModeIcons::getPreferredWidth() const noexcept
{
    const int n = (int) icons.size();
    return n * cellWidth + juce::jmax (0, n - 1) * cellGap;
}

juce::Rectangle<float> CCBModeIcons::cell (int i) const
{
    const float total = (float) getPreferredWidth();
    const float x0 = ((float) getWidth() - total) * 0.5f;
    return { x0 + (float) i * (float) (cellWidth + cellGap), 0.0f, (float) cellWidth, (float) juce::jmin (getHeight(), cellHeight) };
}

int CCBModeIcons::cellAt (juce::Point<float> p) const
{
    for (int i = 0; i < (int) icons.size(); ++i)
        if (cell (i).contains (p))
            return i;
    return -1;
}

void CCBModeIcons::paint (juce::Graphics& g)
{
    using namespace colours;
    for (int i = 0; i < (int) icons.size(); ++i)
    {
        const auto c = cell (i);
        const bool on = isToggle ? selected != 0 : selected == i;
        const bool over = hover == i && isEnabled();
        auto box = c.withHeight (c.getHeight() - 13.0f).reduced (3.0f, 1.0f);

        g.setColour (on ? accent.withAlpha (0.14f) : panel.withAlpha (over ? 0.95f : 0.7f));
        g.fillRoundedRectangle (box, metrics::corner);
        if (on)
        {
            juce::Path frame;
            frame.addRoundedRectangle (box, metrics::corner);
            CCBLookAndFeel::strokeGlow (g, frame, accent, 1.2f, 1.0f);
        }
        else
        {
            g.setColour (over ? accent.withAlpha (0.6f) : line);
            g.drawRoundedRectangle (box, metrics::corner, 1.0f);
        }

        if (icons[(size_t) i].paint)
            icons[(size_t) i].paint (g, box.reduced (6.0f, 4.0f), on ? accent : (over ? text : dim));

        g.setFont (CCBLookAndFeel::titleFont (10.5f));
        g.setColour (on ? accent : (over ? text : dim));
        g.drawText (CCBLookAndFeel::upper (icons[(size_t) i].name), c.withTop (c.getBottom() - 13.0f),
                    juce::Justification::centred, false);
    }
}

void CCBModeIcons::choose (int index)
{
    if (index < 0 || index >= (int) icons.size()) return;
    if (isToggle)
        attachment->setValueAsCompleteGesture (selected != 0 ? 0.0f : 1.0f);
    else
        attachment->setValueAsCompleteGesture ((float) index);
}

void CCBModeIcons::mouseUp (const juce::MouseEvent& e)
{
    if (! isEnabled() || e.mouseWasDraggedSinceMouseDown()) return;
    choose (cellAt (e.position));
}

void CCBModeIcons::mouseMove (const juce::MouseEvent& e)
{
    const int h = cellAt (e.position);
    if (h != hover) { hover = h; repaint(); }
}

void CCBModeIcons::mouseExit (const juce::MouseEvent&)
{
    hover = -1;
    repaint();
}

juce::String CCBModeIcons::getTooltip()
{
    if (hover < 0 || hover >= (int) icons.size()) return {};
    const auto& ic = icons[(size_t) hover];
    return ic.tooltip.isNotEmpty() ? ic.name + " : " + ic.tooltip : ic.name;
}

} // namespace ccb
