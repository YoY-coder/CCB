#include "CCBDrawer.h"

namespace ccb
{

namespace
{
    constexpr int knobCellHeight = 96;
    constexpr int sectionHeight = 22;
    constexpr int pad = 14;
    constexpr int footerHeight = 150;
}

CCBDrawer::CCBDrawer (juce::Colour a) : accent (a)
{
    closeButton.setButtonText (juce::String::fromUTF8 ("×"));
    closeButton.setTooltip (juce::String::fromUTF8 ("Fermer le tiroir"));
    closeButton.setColour (juce::TextButton::buttonOnColourId, accent);
    closeButton.onClick = [this] { setOpen (false); };
    addAndMakeVisible (closeButton);
    getProperties().set ("ccbOverlay", true);
    setVisible (false);
}

CCBDrawer::~CCBDrawer() { stopTimer(); }

void CCBDrawer::addSection (const juce::String& title)
{
    rows.push_back ({ Row::Kind::section, title, {}, sectionHeight });
}

void CCBDrawer::addKnob (juce::Component& knob)
{
    if (rows.empty() || rows.back().kind != Row::Kind::knobs || rows.back().comps.size() >= 3)
        rows.push_back ({ Row::Kind::knobs, {}, {}, knobCellHeight });
    rows.back().comps.push_back (&knob);
    addAndMakeVisible (knob);
}

void CCBDrawer::addWide (juce::Component& comp, int height)
{
    rows.push_back ({ Row::Kind::wide, {}, { &comp }, height });
    addAndMakeVisible (comp);
}

void CCBDrawer::addPair (juce::Component& left, juce::Component& right, int height)
{
    rows.push_back ({ Row::Kind::pair, {}, { &left, &right }, height });
    addAndMakeVisible (left);
    addAndMakeVisible (right);
}

void CCBDrawer::setFooter (juce::Component& o, juce::Component& b, juce::Component& r, juce::Component& a)
{
    output = &o; bypass = &b; rnd = &r; amount = &a;
    for (auto* c : { output, bypass, rnd, amount })
        addAndMakeVisible (c);
}

void CCBDrawer::setOpenBounds (juce::Rectangle<int> r)
{
    openBounds = r;
    setSize (r.getWidth(), r.getHeight());
    resized();   // les elements ont pu etre ajoutes apres la mise a la taille
    applyPosition();
}

void CCBDrawer::setOpen (bool shouldBeOpen, bool animate)
{
    if (shouldBeOpen == open && (animate || juce::exactlyEqual (t, open ? 1.0f : 0.0f)))
        return;
    open = shouldBeOpen;
    if (open) { setVisible (true); toFront (false); }
    if (animate)
        startTimerHz (60);
    else
    {
        t = open ? 1.0f : 0.0f;
        applyPosition();
    }
    if (onOpenChanged) onOpenChanged (open);
}

void CCBDrawer::timerCallback()
{
    const float target = open ? 1.0f : 0.0f;
    t += (target - t) * 0.32f;
    if (std::abs (target - t) < 0.01f) { t = target; stopTimer(); }
    applyPosition();
}

void CCBDrawer::applyPosition()
{
    // Courbe douce, le tiroir glisse depuis la droite
    const float e = 1.0f - (1.0f - t) * (1.0f - t);
    const int offset = juce::roundToInt ((1.0f - e) * (float) (openBounds.getWidth() + 12));
    setTopLeftPosition (openBounds.getX() + offset, openBounds.getY());
    setVisible (t > 0.0f);
}

void CCBDrawer::paint (juce::Graphics& g)
{
    using namespace colours;
    const auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (r.withWidth (8.0f).translated (-8.0f, 0.0f));
    g.setColour (panel.withAlpha (0.97f));
    g.fillRoundedRectangle (r, metrics::corner);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), metrics::corner, 1.0f);
    juce::Path edge;
    edge.startNewSubPath (r.getX() + 1.0f, r.getY() + 10.0f);
    edge.lineTo (r.getX() + 1.0f, r.getBottom() - 10.0f);
    CCBLookAndFeel::strokeGlow (g, edge, accent.withAlpha (0.8f), 1.5f, 0.8f);

    g.setColour (accent);
    g.fillRect (r.getX() + (float) pad, 16.0f, 3.0f, 8.0f);
    g.setColour (text.withAlpha (0.9f));
    g.setFont (CCBLookAndFeel::titleFont (14.0f));
    g.drawText (juce::String::fromUTF8 ("RÉGLAGES"), juce::Rectangle<float> (r.getX() + (float) pad + 10.0f, 8.0f, 200.0f, 24.0f),
                juce::Justification::centredLeft);

    // Titres de section et filet au-dessus du pied
    int y = headerHeight;
    for (auto& row : rows)
    {
        if (row.kind == Row::Kind::section)
        {
            g.setColour (dim);
            g.setFont (CCBLookAndFeel::titleFont (11.5f));
            g.drawText (CCBLookAndFeel::upper (row.title), juce::Rectangle<int> (pad, y + 4, getWidth() - 2 * pad, 16),
                        juce::Justification::centredLeft);
            g.setColour (line.withAlpha (0.7f));
            g.fillRect ((float) pad, (float) (y + row.height - 1), (float) (getWidth() - 2 * pad), 1.0f);
        }
        y += row.height + 4;
    }
    g.setColour (line);
    g.fillRect ((float) pad, (float) (getHeight() - footerHeight - 6), (float) (getWidth() - 2 * pad), 1.0f);
}

void CCBDrawer::resized()
{
    closeButton.setBounds (getWidth() - pad - 30, 8, 30, 26);
    const int w = getWidth() - 2 * pad;
    int y = headerHeight;
    for (auto& row : rows)
    {
        switch (row.kind)
        {
            case Row::Kind::section: break;
            case Row::Kind::knobs:
            {
                const int cw = w / 3;
                for (size_t i = 0; i < row.comps.size(); ++i)
                    row.comps[i]->setBounds (pad + (int) i * cw, y, cw, row.height);
                break;
            }
            case Row::Kind::wide:
                row.comps[0]->setBounds (pad, y, w, row.height);
                break;
            case Row::Kind::pair:
                row.comps[0]->setBounds (pad, y, w / 2 - 3, row.height);
                row.comps[1]->setBounds (pad + w / 2 + 3, y, w - w / 2 - 3, row.height);
                break;
        }
        y += row.height + 4;
    }

    // Pied : Output + Bypass, puis RND + Amount
    if (output != nullptr)
    {
        auto f = juce::Rectangle<int> (pad, getHeight() - footerHeight, w, footerHeight - 8);
        auto top = f.removeFromTop (92);
        output->setBounds (top.removeFromLeft (w / 3));
        top.removeFromLeft (10);
        bypass->setBounds (top.withSizeKeepingCentre (top.getWidth(), 30));
        f.removeFromTop (6);
        rnd->setBounds (f.removeFromLeft (64).withTrimmedTop (10).withHeight (30));
        f.removeFromLeft (12);
        amount->setBounds (f.withHeight (44));
    }
}

} // namespace ccb
