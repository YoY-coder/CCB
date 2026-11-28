#include "CCBInteractiveScreen.h"

namespace ccb
{

namespace { constexpr float fineFactor = 0.125f; }

CCBInteractiveScreen::CCBInteractiveScreen (juce::AudioProcessorValueTreeState& s, juce::Colour a, int framesPerSecond)
    : state (s), accent (a), fps (juce::jlimit (10, 60, framesPerSecond))
{
    setRepaintsOnMouseActivity (false);
    lastTime = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (fps);
}

CCBInteractiveScreen::~CCBInteractiveScreen() { stopTimer(); }

void CCBInteractiveScreen::visibilityChanged()
{
    if (isVisible()) { lastTime = juce::Time::getMillisecondCounterHiRes(); startTimerHz (fps); }
    else             stopTimer();
}

void CCBInteractiveScreen::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.0, 0.1, (now - lastTime) * 0.001);
    lastTime = now;
    advance (dt);
}

void CCBInteractiveScreen::advance (float seconds)
{
    tick (seconds);
    repaint();
}

void CCBInteractiveScreen::bindDrag (const juce::String& paramID, Axis axis, bool alt, float pixels, const juce::String& name)
{
    auto* p = state.getParameter (paramID);
    jassert (p != nullptr);
    if (p == nullptr) return;
    registerParam (*this, paramID);
    bindings.push_back ({ p, axis, alt, juce::jmax (20.0f, pixels), name.isNotEmpty() ? name : p->getName (32) });
}

juce::String CCBInteractiveScreen::valueText (const juce::String& paramID) const
{
    auto* p = state.getParameter (paramID);
    if (p == nullptr) return {};
    auto t = p->getCurrentValueAsText();
    const auto unit = p->getLabel();
    return unit.isEmpty() || t.endsWith (unit) ? t : t + " " + unit;
}

void CCBInteractiveScreen::setNormalised (const juce::String& paramID, float v)
{
    if (auto* p = state.getParameter (paramID))
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v));
}

void CCBInteractiveScreen::beginGesture (const juce::String& paramID)
{
    if (auto* p = state.getParameter (paramID)) p->beginChangeGesture();
}

void CCBInteractiveScreen::endGesture (const juce::String& paramID)
{
    if (auto* p = state.getParameter (paramID)) p->endChangeGesture();
}

juce::Point<float> CCBInteractiveScreen::fineDelta (const juce::MouseEvent& e)
{
    const auto d = e.position - lastReal;
    lastReal = e.position;
    return d * (e.mods.isShiftDown() ? fineFactor : 1.0f);
}

//==============================================================================
void CCBInteractiveScreen::mouseDown (const juce::MouseEvent& e)
{
    lastReal = e.position;
    accumulated = {};
    controlCaptured = controlMouseDown (e);
    if (controlCaptured) { dragging = true; return; }
    if (! dragArea().contains (e.position) || e.mods.isPopupMenu()) return;

    dragging = true;
    for (auto& b : bindings)
    {
        b.active = b.alt == e.mods.isAltDown();
        if (b.active)
        {
            b.start = b.param->getValue();
            b.param->beginChangeGesture();
        }
    }
    repaint();
}

void CCBInteractiveScreen::mouseDrag (const juce::MouseEvent& e)
{
    if (controlCaptured) { controlMouseDrag (e); return; }
    if (! dragging) return;
    accumulated += fineDelta (e);
    for (auto& b : bindings)
        if (b.active)
        {
            const float d = b.axis == Axis::horizontal ? accumulated.x : -accumulated.y;
            b.param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, b.start + d / b.pixels));
        }
    repaint();
}

void CCBInteractiveScreen::mouseUp (const juce::MouseEvent& e)
{
    if (controlCaptured) { controlMouseUp (e); controlCaptured = false; dragging = false; return; }
    for (auto& b : bindings)
        if (b.active) { b.param->endChangeGesture(); b.active = false; }
    dragging = false;
    repaint();
}

void CCBInteractiveScreen::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (controlDoubleClick (e)) return;
    if (! dragArea().contains (e.position)) return;
    for (auto& b : bindings)
        if (b.alt == e.mods.isAltDown())
        {
            b.param->beginChangeGesture();
            b.param->setValueNotifyingHost (b.param->getDefaultValue());
            b.param->endChangeGesture();
        }
}

void CCBInteractiveScreen::mouseMove (const juce::MouseEvent& e)
{
    const bool h = dragArea().contains (e.position);
    if (h != hovering) { hovering = h; repaint(); }
}

void CCBInteractiveScreen::mouseEnter (const juce::MouseEvent& e) { mouseMove (e); }
void CCBInteractiveScreen::mouseExit (const juce::MouseEvent&) { hovering = false; repaint(); }

juce::String CCBInteractiveScreen::hintText() const
{
    juce::String h;
    bool hasAlt = false;
    for (auto& b : bindings)
    {
        if (b.alt) { hasAlt = true; continue; }
        h << (b.axis == Axis::horizontal ? juce::String::fromUTF8 ("↔ ") : juce::String::fromUTF8 ("↕ "))
          << b.name.toUpperCase() << " " << valueText (b.param->getParameterID()) << "    ";
    }
    for (auto& b : bindings)
        if (b.alt)
            h << "ALT " << (b.axis == Axis::horizontal ? juce::String::fromUTF8 ("↔ ") : juce::String::fromUTF8 ("↕ "))
              << b.name.toUpperCase() << " " << valueText (b.param->getParameterID()) << "    ";
    if (! bindings.empty())
        h << (hasAlt ? "" : "") << "SHIFT = FIN";
    return h;
}

//==============================================================================
void CCBInteractiveScreen::paintScreenBackground (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour acc)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0b0d12), r.getCentreX(), r.getCentreY(),
                                             juce::Colour (0xff040508), r.getX(), r.getY(), true));
    g.fillRoundedRectangle (r, 6.0f);
    juce::ColourGradient glow (acc.withAlpha (0.05f), r.getCentreX(), r.getCentreY(),
                               juce::Colours::transparentBlack, r.getX(), r.getY(), true);
    g.setGradientFill (glow);
    g.fillRoundedRectangle (r, 6.0f);
}

void CCBInteractiveScreen::paintScanlines (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    for (float y = r.getY() + 1.0f; y < r.getBottom(); y += 3.0f)
        g.fillRect (r.getX(), y, r.getWidth(), 1.0f);
}

void CCBInteractiveScreen::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    paintScreenBackground (g, r, accent);
    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (getLocalBounds().reduced (1));
        paintContent (g);
    }
    paintScanlines (g, r);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

    if ((hovering || dragging) && isEnabled())
    {
        const auto hint = hintText();
        if (hint.isNotEmpty())
        {
            auto band = r.reduced (10.0f, 8.0f).removeFromBottom (18.0f);
            g.setColour (juce::Colour (0xff05060a).withAlpha (0.75f));
            g.fillRect (band.expanded (4.0f, 1.0f));
            g.setColour (accent.withAlpha (dragging ? 1.0f : 0.8f));
            g.setFont (CCBLookAndFeel::monoFont (13.0f));
            g.drawText (hint, band, juce::Justification::centredLeft, true);
        }
    }
}

} // namespace ccb
