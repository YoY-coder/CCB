#include "PluginEditor.h"

namespace
{
    using Crush = ccb::CrushProcessor;
    using IDs = Crush::IDs;
    namespace col = ccb::colours;

    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    constexpr float W = (float) CCBCrushProcessor::baseWidth;
    constexpr float H = (float) CCBCrushProcessor::baseHeight;

    const juce::Colour accent = col::electric;

    const juce::Rectangle<int> padBounds { 24, 64, (int) W - 48, 466 };

    juce::String rateText (float hz, float host)
    {
        if (host > 0.0f && hz >= host * 0.999f)
            return "MAX " + juce::String (host / 1000.0f, 1) + " kHz";
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz";
    }
}

//==============================================================================
CCBCrushEditor::Drawer::Drawer (CCBCrushProcessor& p)
    : proc (p),
      spread (p.getState(), IDs::spread, "Spread", fr ("Décalage du rate et de l'horloge entre gauche et droite : crush stéréo large."), accent),
      gate   (p.getState(), IDs::gate,   "Gate",   fr ("Coupe doucement le signal crushé dans les silences (évite le grésillement de fond aux bits très bas)."), accent),
      output (p.getState(), IDs::output, "Output", fr ("Volume de sortie (-24 à +12 dB). Le niveau est déjà compensé automatiquement."), col::cyan, true),
      dither (p.getState(), IDs::dither, "DITHER", fr ("Ajoute un dither TPDF avant la quantification : grain plus « bruit » que « distorsion »."), accent),
      bypass (p.getState(), IDs::bypass, "BYPASS", fr ("Contourne l'effet, sans clic."), col::magenta),
      amount (p.getState(), CCBCrushProcessor::rndAmountID, "Amount",
              fr ("Ampleur du RND : faible = petites variations, élevé = tirage complet (jusqu'à 2 bits et 500 Hz)."),
              col::magenta, false, ccb::CCBKnob::Style::linear)
{
    for (auto* c : std::initializer_list<juce::Component*> { &spread, &gate, &output, &dither, &bypass, &rnd, &amount })
        addAndMakeVisible (c);
    rnd.setTooltip (fr ("Tire de nouveaux réglages dans des plages musicales. Output, Bypass et Gate ne bougent jamais."));
}

void CCBCrushEditor::Drawer::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (3.0f, 4.0f), ccb::metrics::corner);
    g.setColour (col::panel.withAlpha (0.97f));
    g.fillRoundedRectangle (r, ccb::metrics::corner);
    ccb::CCBLookAndFeel::drawPanel (g, r, fr ("Réglages"), accent);
}

void CCBCrushEditor::Drawer::resized()
{
    auto a = getLocalBounds().withTrimmedTop (36).reduced (12, 4);
    auto row = a.removeFromTop (104);
    const int w = row.getWidth() / 3;
    spread.setBounds (row.removeFromLeft (w).reduced (2, 0));
    gate.setBounds (row.removeFromLeft (w).reduced (2, 0));
    output.setBounds (row.reduced (2, 0));
    a.removeFromTop (14);
    auto t = a.removeFromTop (30);
    dither.setBounds (t.removeFromLeft (t.getWidth() / 2).reduced (3, 0));
    bypass.setBounds (t.reduced (3, 0));
    a.removeFromTop (16);
    auto r3 = a.removeFromTop (44);
    rnd.setBounds (r3.removeFromLeft (70).withTrimmedTop (8).reduced (2, 0));
    r3.removeFromLeft (12);
    amount.setBounds (r3);
}

//==============================================================================
CCBCrushEditor::Content::Content (CCBCrushProcessor& p)
    : proc (p),
      modes (p.getState(), IDs::mode),
      pad ({ [&p] { return p.getCrush().getEffectiveBits(); },
             [&p] { return p.getCrush().getEffectiveRateHz(); },
             [&p] { return p.getCrush().getHostRate(); },
             [&p] (float* in, float* out, int n) { return p.getCrush().readScope (in, out, n); },
             [&p] { return p.getState().getRawParameterValue (IDs::jitter)->load() * 0.01f; },
             [&p] { return p.getState().getRawParameterValue (IDs::wander)->load() * 0.01f; },
             [&p] { return p.getState().getRawParameterValue (IDs::bypass)->load() > 0.5f; } },
           p.getState(), IDs::bits, IDs::rate),
      bitsValue (p.getState(), IDs::bits, [] (float v) { return juce::String (v, 1) + " BIT"; }),
      rateValue (p.getState(), IDs::rate, [&p] (float v) { return rateText (v, p.getCrush().getHostRate()); }),
      drive  (p.getState(), IDs::drive,  "Drive",  fr ("Gain d'entrée (0 à +24 dB) avec soft-clip doux : on attaque le crush plus fort, "
                                                       "comme on pousse l'entrée d'un vieux sampler."), accent),
      alias  (p.getState(), IDs::alias,  "Alias",  fr ("0 % : crush lisse, filtré comme un vieux convertisseur. "
                                                       "100 % : crush brut, escaliers et repliement métallique."), accent),
      jitter (p.getState(), IDs::jitter, "Jitter", fr ("Instabilité de l'horloge et de la quantification : le numérique devient sale et organique."), accent),
      wander (p.getState(), IDs::wander, "Wander", fr ("Le point Bits / Rate dérive lentement tout seul autour du réglage : le crush respire."), accent),
      mix    (p.getState(), IDs::mix,    "Mix",    fr ("Dosage entre le son d'origine et le son crushé."), col::cyan),
      drawer (p)
{
    for (auto* c : std::initializer_list<juce::Component*> { &modes, &drawerButton, &pad, &padRnd, &bitsValue, &rateValue,
                                                             &drive, &alias, &jitter, &wander, &mix, &drawer })
        addAndMakeVisible (c);

    pad.setTooltip (fr ("Glisser : Rate (horizontal) et Bits (vertical). Shift + glisser = réglage fin. "
                        "Double-clic = valeurs par défaut. Ligne pâle : entrée, ligne néon : sortie."));
    bitsValue.setTooltip (fr ("Résolution (1 à 24 bits, continu). Cliquer pour taper une valeur."));
    rateValue.setTooltip (fr ("Fréquence d'échantillonnage du crush (200 Hz à celle d'Ableton, continu). "
                              "Cliquer pour taper une valeur (ex. 8k ou 8000)."));
    bitsValue.justification = juce::Justification::centredRight;
    rateValue.justification = juce::Justification::centredLeft;

    drawerButton.setButtonText (fr ("\xe2\x8b\xaf"));
    drawerButton.setClickingTogglesState (true);
    drawerButton.setColour (juce::TextButton::buttonOnColourId, accent);
    drawerButton.setTooltip (fr ("Plus de réglages : Spread, Dither, Gate, Output, Bypass, RND et Amount."));
    drawerButton.onClick = [this] { setDrawer (drawerButton.getToggleState()); };

    Crush::addRandomRanges (randomizer);
    padRnd.setColour (juce::TextButton::buttonOnColourId, col::magenta);
    padRnd.setTooltip (fr ("Tire de nouveaux réglages dans des plages musicales (Amount dans le tiroir)."));
    padRnd.onClick = [this] { randomize(); };
    drawer.rnd.onClick = [this] { randomize(); };

    setDrawer (proc.drawerOpen.load());
}

void CCBCrushEditor::Content::randomize()
{
    const float a = proc.getState().getRawParameterValue (CCBCrushProcessor::rndAmountID)->load() * 0.01f;
    randomizer.randomize (proc.getState(), a, rng);
}

void CCBCrushEditor::Content::setDrawer (bool open)
{
    proc.drawerOpen = open;
    drawerButton.setToggleState (open, juce::dontSendNotification);
    drawer.setVisible (open);
    padRnd.setVisible (! open);
}

void CCBCrushEditor::Content::paint (juce::Graphics& g)
{
    using L = ccb::CCBLookAndFeel;
    L::drawBackground (g, getLocalBounds().toFloat());

    // En-tete, titre avec franges RVB
    auto title = [&g] (const juce::String& t, juce::Rectangle<float> r, juce::Colour c)
    {
        g.setColour (col::fringeRed.withAlpha (0.5f));  g.drawText (t, r.translated (-1.5f, 0.0f), juce::Justification::centredLeft);
        g.setColour (col::fringeBlue.withAlpha (0.5f)); g.drawText (t, r.translated (1.5f, 0.0f), juce::Justification::centredLeft);
        g.setColour (c);                                 g.drawText (t, r, juce::Justification::centredLeft);
    };
    g.setFont (L::titleFont (30.0f));
    title ("CCB", juce::Rectangle<float> (24.0f, 12.0f, 80.0f, 40.0f), accent);
    g.setColour (col::text);
    g.drawText ("// CRUSH", juce::Rectangle<float> (92.0f, 12.0f, 200.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (L::monoFont (14.0f));
    g.drawText ("broken converter unit", juce::Rectangle<float> (232.0f, 20.0f, 220.0f, 28.0f), juce::Justification::centredLeft);
    g.drawText ("v" JucePlugin_VersionString, juce::Rectangle<float> (480.0f, 20.0f, 100.0f, 28.0f), juce::Justification::centredRight);

    // Separateur entre les deux valeurs neon
    const float cy = 564.0f;
    g.setColour (col::fringeRed.withAlpha (0.6f));
    g.fillEllipse (W * 0.5f - 4.5f - 1.5f, cy - 4.5f, 9.0f, 9.0f);
    g.setColour (col::fringeBlue.withAlpha (0.6f));
    g.fillEllipse (W * 0.5f - 4.5f + 1.5f, cy - 4.5f, 9.0f, 9.0f);
    g.setColour (accent);
    g.fillEllipse (W * 0.5f - 4.0f, cy - 4.0f, 8.0f, 8.0f);

    if (effectiveText.isNotEmpty())
    {
        g.setColour (col::dim);
        g.setFont (L::monoFont (13.0f));
        g.drawText (effectiveText, juce::Rectangle<float> (0.0f, 588.0f, W, 16.0f), juce::Justification::centred);
    }

    g.setColour (col::dim);
    g.setFont (L::monoFont (13.0f));
    g.drawText (footer, juce::Rectangle<float> (24.0f, H - 24.0f, W - 48.0f, 20.0f), juce::Justification::centredLeft);
}

void CCBCrushEditor::Content::resized()
{
    modes.setBounds ((int) W - 24 - 60 - 16 - 300, 6, 300, 52);
    drawerButton.setBounds ((int) W - 24 - 60, 15, 60, 30);

    pad.setBounds (padBounds);
    padRnd.setBounds (padBounds.getRight() - 66, padBounds.getY() + 10, 56, 24);
    drawer.setBounds (padBounds.getRight() - 322, padBounds.getY() + 10, 312, 262);

    bitsValue.setBounds ((int) (W * 0.5f) - 22 - 320, 538, 320, 52);
    rateValue.setBounds ((int) (W * 0.5f) + 22, 538, 360, 52);

    const int kw = 124, gap = 14, total = 5 * kw + 4 * gap;
    int x = ((int) W - total) / 2;
    for (auto* k : { &drive, &alias, &jitter, &wander, &mix })
    {
        k->setBounds (x, 610, kw, 120);
        x += kw + gap;
    }
}

//==============================================================================
CCBCrushEditor::CCBCrushEditor (CCBCrushProcessor& p)
    : AudioProcessorEditor (p), proc (p), content (p)
{
    // Lire la taille memorisee AVANT de poser les limites (qui redimensionnent)
    const int savedW = proc.uiWidth.load(), savedH = proc.uiHeight.load();

    setLookAndFeel (&lnf);
    content.setLookAndFeel (&lnf);
    addAndMakeVisible (content);
    content.setBounds (0, 0, (int) W, (int) H);

    setResizable (true, true);
    setResizeLimits ((int) (W * 0.6f), (int) (H * 0.6f), (int) (W * 2.5f), (int) (H * 2.5f));
    getConstrainer()->setFixedAspectRatio (W / H);
    ready = true;
    setSize (savedW, savedH);

    startTimerHz (12);
    timerCallback();
}

CCBCrushEditor::~CCBCrushEditor()
{
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void CCBCrushEditor::resized()
{
    const float scale = (float) getWidth() / W;
    content.setTransform (juce::AffineTransform::scale (scale));
    if (! ready)
        return;
    proc.uiWidth  = getWidth();
    proc.uiHeight = getHeight();
}

void CCBCrushEditor::timerCallback()
{
    auto& c = proc.getCrush();
    const float host = c.getHostRate();

    juce::String f = fr ("latence 0 éch.");
    if (host > 0.0f)
        f << "  //  " << juce::String (host / 1000.0f, 1) << " kHz";
    f << fr ("  //  pad : shift = réglage fin, double-clic = défaut  //  clic sur une valeur = la taper");
    if (f != content.footer)
    {
        content.footer = f;
        content.repaint (0, (int) H - 30, (int) W, 30);
    }

    // Position effective (Wander) affichee en petit sous les valeurs
    juce::String e;
    if (proc.getState().getRawParameterValue (IDs::wander)->load() > 0.05f)
        e = fr ("dérive : ") + juce::String (c.getEffectiveBits(), 1) + " bit  " + fr ("\xc2\xb7") + "  "
            + rateText (c.getEffectiveRateHz(), host);
    if (e != content.effectiveText)
    {
        content.effectiveText = e;
        content.repaint (0, 586, (int) W, 20);
    }
    content.rateValue.repaint();   // le texte "MAX" depend de la frequence de l'hote
}
