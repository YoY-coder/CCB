#include "CCBModuleLayout.h"

namespace ccb
{

namespace
{
    juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

    /** Bouton "⋯" : trois points dessines (independant des polices). */
    struct DotsLookAndFeel : public CCBLookAndFeel
    {
        void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool) override
        {
            const auto c = b.getLocalBounds().toFloat().getCentre();
            const auto accent = b.findColour (juce::TextButton::buttonOnColourId);
            g.setColour (b.getToggleState() ? accent : (over ? colours::text : colours::dim));
            for (int i = -1; i <= 1; ++i)
                g.fillEllipse (juce::Rectangle<float> (4.5f, 4.5f).withCentre (c.translated ((float) i * 8.0f, 0.0f)));
        }
    };
    DotsLookAndFeel& dotsLnf() { static DotsLookAndFeel l; return l; }
}

CCBModuleLayout::CCBModuleLayout (juce::AudioProcessorValueTreeState& s, const juce::String& n, const juce::String& sub,
                                  juce::Colour a, const juce::String& amountID)
    : drawer (a), state (s), name (n), subtitle (sub), accent (a), rndAmountID (amountID)
{
    setSize (baseWidth, baseHeight);
    addAndMakeVisible (knobRow);

    drawerButton.setLookAndFeel (&dotsLnf());
    drawerButton.setClickingTogglesState (false);
    drawerButton.setColour (juce::TextButton::buttonOnColourId, accent);
    drawerButton.setTooltip (fr ("Tous les autres réglages (Output, Bypass, RND...)"));
    drawerButton.onClick = [this] { drawer.setOpen (! drawer.isOpen()); };
    addAndMakeVisible (drawerButton);
    drawer.onOpenChanged = [this] (bool o) { drawerButton.setToggleState (o, juce::dontSendNotification); };

    for (auto* b : { &cornerRnd, &drawerRnd })
    {
        b->setColour (juce::TextButton::buttonOnColourId, colours::magenta);
        b->setTooltip (fr ("Tire de nouveaux réglages dans des plages musicales (ampleur : Amount, dans le tiroir). "
                           "Output et Bypass ne bougent jamais."));
        b->onClick = [this] { randomize(); };
    }
    cornerRnd.getProperties().set ("ccbOverlay", true);
    addAndMakeVisible (cornerRnd);

    addChildComponent (drawer);
    addMouseListener (this, true);   // pour refermer le tiroir quand on clique ailleurs
    startTimerHz (4);
}

CCBModuleLayout::~CCBModuleLayout()
{
    removeMouseListener (this);
    drawerButton.setLookAndFeel (nullptr);
    stopTimer();
}

void CCBModuleLayout::addHeaderItem (juce::Component& c, int width)
{
    headerItems.push_back ({ &c, width });
    addAndMakeVisible (c);
    resized();
}

void CCBModuleLayout::setScreen (juce::Component& c)
{
    screen = &c;
    addAndMakeVisible (c, 0);
    resized();
}

void CCBModuleLayout::addScreenOverlay (juce::Component& c, juce::Rectangle<int> rel)
{
    c.getProperties().set ("ccbOverlay", true);
    overlays.push_back ({ &c, rel });
    addAndMakeVisible (c);
    resized();
}

void CCBModuleLayout::moveScreenOverlay (juce::Component& c, juce::Rectangle<int> rel)
{
    for (auto& o : overlays)
        if (o.comp == &c) { o.rel = rel; c.setBounds (rel + screenBounds.getPosition()); }
}

void CCBModuleLayout::setStandardDrawerFooter (const juce::String& outputID, const juce::String& bypassID)
{
    outputKnob = std::make_unique<CCBKnob> (state, outputID, "Output", fr ("Volume de sortie (-24 à +12 dB)."), accent);
    bypassToggle = std::make_unique<CCBToggle> (state, bypassID, "BYPASS", fr ("Contourne l'effet, sans clic."), colours::magenta);
    amountKnob = std::make_unique<CCBKnob> (state, rndAmountID, "Amount",
                                            fr ("Ampleur du RND : faible = petites variations autour du réglage, 100 % = tirage complet."),
                                            colours::magenta, false, CCBKnob::Style::linear);
    drawer.setFooter (*outputKnob, *bypassToggle, drawerRnd, *amountKnob);
    resized();
}

void CCBModuleLayout::randomize()
{
    float amount = 0.5f;
    if (auto* p = state.getRawParameterValue (rndAmountID))
        amount = p->load() * 0.01f;
    randomizer.randomize (state, amount, rng);
}

void CCBModuleLayout::timerCallback()
{
    if (! footerText) return;
    const auto f = footerText();
    if (f != footer)
    {
        footer = f;
        repaint (0, baseHeight - 26, baseWidth, 26);
    }
}

void CCBModuleLayout::paint (juce::Graphics& g)
{
    using L = CCBLookAndFeel;
    L::drawBackground (g, getLocalBounds().toFloat());

    // En-tete : CCB (accent) // NOM, sous-titre
    g.setFont (L::titleFont (28.0f));
    g.setColour (accent);
    g.drawText ("CCB", juce::Rectangle<float> (22.0f, 9.0f, 70.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (colours::text);
    g.drawText ("// " + name.toUpperCase(), juce::Rectangle<float> (86.0f, 9.0f, 230.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (colours::dim);
    g.setFont (L::monoFont (13.0f));
    g.drawText (subtitle, juce::Rectangle<float> (24.0f, 40.0f, 300.0f, 16.0f), juce::Justification::centredLeft);

    // Pied de page
    g.setFont (L::monoFont (12.5f));
    g.drawText (footer, juce::Rectangle<float> (22.0f, (float) baseHeight - 22.0f, (float) baseWidth - 44.0f, 18.0f),
                juce::Justification::centredLeft);
    g.drawText (fr ("shift = réglage fin  //  double-clic = défaut"),
                juce::Rectangle<float> (22.0f, (float) baseHeight - 22.0f, (float) baseWidth - 44.0f, 18.0f),
                juce::Justification::centredRight);
}

void CCBModuleLayout::paintOverChildren (juce::Graphics& g)
{
    // Assombrit legerement le reste quand le tiroir est ouvert
    if (drawer.isVisible())
    {
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillRect (getLocalBounds().withRight (drawer.getX()).withTrimmedTop (headerHeight));
    }
}

void CCBModuleLayout::mouseDown (const juce::MouseEvent& e)
{
    // Clic en dehors du tiroir (et hors du bouton "⋯") : il se referme
    const auto p = e.getEventRelativeTo (this).getPosition();
    if (drawer.isOpen() && ! drawer.getBounds().contains (p) && ! drawerButton.getBounds().contains (p))
        drawer.setOpen (false);
}

void CCBModuleLayout::resized()
{
    // En-tete
    drawerButton.setBounds (baseWidth - 16 - 48, 12, 48, 34);
    int total = 0;
    for (auto& h : headerItems) total += h.width;
    total += juce::jmax (0, (int) headerItems.size() - 1) * 18;
    // Centre dans l'espace libre entre le titre (~330 px) et le bouton du tiroir
    const int left = 330, right = baseWidth - 16 - 48 - 16;
    int x = left + juce::jmax (0, (right - left - total) / 2);
    for (auto& h : headerItems)
    {
        h.comp->setBounds (x, 5, h.width, 50);
        x += h.width + 18;
    }

    // Ecran (~2/3 de la hauteur), rangee de potards, pied
    screenBounds = { 16, headerHeight + 2, baseWidth - 32, 418 };
    if (screen != nullptr) screen->setBounds (screenBounds);
    for (auto& o : overlays) o.comp->setBounds (o.rel + screenBounds.getPosition());
    cornerRnd.setBounds (screenBounds.getRight() - 62, screenBounds.getY() + 8, 52, 24);

    knobRow.setBounds (16, screenBounds.getBottom() + 8, baseWidth - 32, baseHeight - 26 - (screenBounds.getBottom() + 8));

    drawer.setOpenBounds ({ baseWidth - 16 - 340, headerHeight + 2, 340, baseHeight - 26 - (headerHeight + 2) });
}

} // namespace ccb
