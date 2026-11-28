#include "PluginEditor.h"

namespace
{
    using Dly = ccb::DelayProcessor;
    using IDs = Dly::IDs;
    namespace col = ccb::colours;
    using L = ccb::CCBLookAndFeel;

    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    constexpr float W = (float) CCBDelayProcessor::baseWidth;
    constexpr float H = (float) CCBDelayProcessor::baseHeight;
    constexpr int drawerWidth = 300;

    const juce::Colour accent = col::coral;

    const juce::Rectangle<int> screenBounds { 16, 54, (int) W - 32, 384 };
}

//==============================================================================
// Icones de mode
//==============================================================================
CCBDelayEditor::ModeIcons::ModeIcons (juce::AudioProcessorValueTreeState& state, juce::Colour a)
    : accent (a)
{
    auto* p = state.getParameter (IDs::mode);
    attachment = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v)
    {
        selected = juce::jlimit (0, 2, juce::roundToInt (v));
        repaint();
    });
    attachment->sendInitialUpdate();
}

juce::String CCBDelayEditor::ModeIcons::getTooltipFor (int i) const
{
    switch (i)
    {
        case 0:  return fr ("STEREO : gauche et droite répètent ensemble.");
        case 1:  return fr ("PING-PONG : les répétitions alternent entre gauche et droite.");
        case 2:  return fr ("MID-SIDE : le centre (Mid) et les côtés (Side) ont chacun leurs échos. "
                            "Le potard Width devient M/S Focus.");
        default: return {};
    }
}

void CCBDelayEditor::ModeIcons::paint (juce::Graphics& g)
{
    const float w = (float) getWidth() / 3.0f;
    for (int i = 0; i < 3; ++i)
    {
        auto r = juce::Rectangle<float> (w * (float) i, 0.0f, w, (float) getHeight()).reduced (3.0f, 1.0f);
        const bool on = i == selected, over = i == hover;
        g.setColour (col::panel.brighter (over ? 0.15f : 0.0f));
        g.fillRoundedRectangle (r, 4.0f);
        juce::Path frame;
        frame.addRoundedRectangle (r, 4.0f);
        L::strokeGlow (g, frame, on ? accent : col::panelEdge.brighter (0.3f), on ? 1.5f : 1.0f, on ? 0.8f : 0.0f);

        const auto c = on ? accent : (over ? col::text : col::dim);
        const auto icon = r.removeFromLeft (r.getHeight() * 1.3f).reduced (6.0f, 7.0f);
        juce::Path p;
        const float cx = icon.getCentreX(), cy = icon.getCentreY(), iw = icon.getWidth(), ih = icon.getHeight();
        if (i == 0)
        {
            // Deux pistes paralleles
            p.startNewSubPath (icon.getX(), cy - ih * 0.22f); p.lineTo (icon.getRight(), cy - ih * 0.22f);
            p.startNewSubPath (icon.getX(), cy + ih * 0.22f); p.lineTo (icon.getRight(), cy + ih * 0.22f);
            for (int k = 0; k < 3; ++k)
            {
                const float x = icon.getX() + iw * (0.2f + 0.3f * (float) k);
                p.addEllipse (x - 1.5f, cy - ih * 0.22f - 1.5f, 3.0f, 3.0f);
                p.addEllipse (x - 1.5f, cy + ih * 0.22f - 1.5f, 3.0f, 3.0f);
            }
        }
        else if (i == 1)
        {
            // Zigzag gauche / droite
            p.startNewSubPath (icon.getX(), cy - ih * 0.4f);
            p.lineTo (icon.getX() + iw * 0.33f, cy + ih * 0.4f);
            p.lineTo (icon.getX() + iw * 0.66f, cy - ih * 0.4f);
            p.lineTo (icon.getRight(), cy + ih * 0.4f);
        }
        else
        {
            // Un point au centre, deux arcs sur les cotes
            p.addEllipse (cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
            p.addCentredArc (cx, cy, iw * 0.32f, ih * 0.45f, 0.0f, -2.4f, -0.75f, true);
            p.addCentredArc (cx, cy, iw * 0.32f, ih * 0.45f, 0.0f, 0.75f, 2.4f, true);
            p.addCentredArc (cx, cy, iw * 0.5f, ih * 0.6f, 0.0f, -2.5f, -0.65f, true);
            p.addCentredArc (cx, cy, iw * 0.5f, ih * 0.6f, 0.0f, 0.65f, 2.5f, true);
        }
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setFont (L::titleFont (12.0f));
        g.drawText (i == 0 ? "STEREO" : i == 1 ? "PING-PONG" : "M-S", r, juce::Justification::centredLeft);
    }
}

void CCBDelayEditor::ModeIcons::mouseDown (const juce::MouseEvent& e)
{
    const int i = juce::jlimit (0, 2, (int) (e.position.x / ((float) getWidth() / 3.0f)));
    attachment->setValueAsCompleteGesture ((float) i);
}

void CCBDelayEditor::ModeIcons::mouseMove (const juce::MouseEvent& e)
{
    const int i = juce::jlimit (0, 2, (int) (e.position.x / ((float) getWidth() / 3.0f)));
    if (i != hover)
    {
        hover = i;
        setTooltip (getTooltipFor (i));
        repaint();
    }
}

//==============================================================================
void CCBDelayEditor::DrawerButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f, 1.0f);
    const bool open = getToggleState();
    g.setColour (col::panel.brighter (over ? 0.15f : 0.0f).darker (down ? 0.2f : 0.0f));
    g.fillRoundedRectangle (r, 4.0f);
    juce::Path frame;
    frame.addRoundedRectangle (r, 4.0f);
    L::strokeGlow (g, frame, open ? accent : col::panelEdge.brighter (0.3f), open ? 1.5f : 1.0f, open ? 0.8f : 0.0f);
    g.setColour (open || over ? accent : col::text);
    for (int k = -1; k <= 1; ++k)
        g.fillEllipse (r.getCentreX() + (float) k * 8.0f - 2.2f, r.getCentreY() - 2.2f, 4.4f, 4.4f);
}

//==============================================================================
// Tiroir
//==============================================================================
CCBDelayEditor::Drawer::Drawer (CCBDelayProcessor& p)
    : proc (p),
      offset (p.getState(), IDs::offset, "Offset",
              fr ("Décale le temps de droite par rapport à la gauche (Stereo), ou du Side par rapport au Mid (Mid-Side) : "
                  "élargit et fait swinguer les échos. Aussi réglable avec la petite poignée de l'écran."), accent, true),
      duck (p.getState(), IDs::duck, "Ducking",
            fr ("Les répétitions s'effacent quand le son entrant joue et remontent dans les silences."), accent),
      output (p.getState(), IDs::output, "Output", fr ("Volume de sortie (-24 à +12 dB)."), col::cyan, true),
      timeChange (p.getState(), IDs::timeChange, "Time change", { "Tape", "Jump" },
                  fr ("Changement de temps. Tape : la bande glisse vers le nouveau temps (le pitch varie). "
                      "Jump : fondu propre vers le nouveau temps, sans variation de pitch."), accent),
      pingPongStart (p.getState(), IDs::pingPongStart, "Ping-pong start", { "L", "R" },
                     fr ("Côté de la première répétition en mode Ping-Pong."), accent),
      bypass (p.getState(), IDs::bypass, "BYPASS", fr ("Contourne l'effet, sans clic."), col::magenta),
      amount (p.getState(), CCBDelayProcessor::rndAmountID, "Amount",
              fr ("Ampleur du RND : faible = petites variations, élevé = tirage complet (feedback plus fort possible)."),
              col::magenta, false, ccb::CCBKnob::Style::linear)
{
    for (auto* c : std::initializer_list<juce::Component*> { &offset, &duck, &output, &timeChange, &pingPongStart, &bypass, &rnd, &amount })
        addAndMakeVisible (c);

    rnd.setColour (juce::TextButton::buttonOnColourId, col::magenta);
    rnd.setTooltip (fr ("Tire de nouveaux réglages dans des plages musicales. En Sync, seules des divisions "
                        "musicales sont tirées. Output et Bypass ne bougent jamais."));
    rnd.onClick = [this]
    {
        auto& st = proc.getState();
        ccb::Randomizer r;
        Dly::addRandomRanges (r, st.getRawParameterValue (IDs::sync)->load() > 0.5f);
        r.randomize (st, st.getRawParameterValue (CCBDelayProcessor::rndAmountID)->load() * 0.01f, rng);
    };
}

void CCBDelayEditor::Drawer::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::background.withAlpha (0.96f));
    g.fillRoundedRectangle (r, 6.0f);
    L::drawPanel (g, r, fr ("Réglages"), accent);
}

void CCBDelayEditor::Drawer::resized()
{
    auto a = getLocalBounds().withTrimmedTop (38).reduced (14, 4);
    auto row = a.removeFromTop (98);
    offset.setBounds (row.removeFromLeft (row.getWidth() / 2).reduced (8, 0));
    duck.setBounds (row.reduced (8, 0));
    a.removeFromTop (6);
    timeChange.setBounds (a.removeFromTop (46));
    a.removeFromTop (6);
    pingPongStart.setBounds (a.removeFromTop (46));
    a.removeFromTop (6);
    auto row2 = a.removeFromTop (84);
    output.setBounds (row2.removeFromLeft (110));
    row2.removeFromLeft (16);
    bypass.setBounds (row2.withSizeKeepingCentre (row2.getWidth(), 30));
    a.removeFromTop (4);
    auto row3 = a.removeFromTop (40);
    rnd.setBounds (row3.removeFromLeft (64).withTrimmedTop (8).reduced (1, 0));
    row3.removeFromLeft (12);
    amount.setBounds (row3);
}

//==============================================================================
// Contenu
//==============================================================================
CCBDelayEditor::Content::Content (CCBDelayProcessor& p)
    : proc (p),
      display (p, accent),
      modes (p.getState(), accent),
      drawer (p),
      timeMs   (p.getState(), IDs::time,     "Time",     fr ("Temps de retard libre (1 ms à 2 s). Clic sur l'étiquette de l'écran : passer en Sync."), accent),
      timeDiv  (p.getState(), IDs::division, "Time",     fr ("Temps synchronisé au tempo (1/64 à 2 mesures ; D = pointé, T = triolet). "
                                                            "Clic sur l'étiquette de l'écran : passer en ms."), accent),
      feedback (p.getState(), IDs::feedback, "Feedback", fr ("Quantité de répétitions (0 à 110 %). Au-delà de 100 % : auto-oscillation, "
                                                            "toujours contenue par une saturation douce."), accent),
      tone     (p.getState(), IDs::tone,     "Tone",     fr ("À gauche, les répétitions s'assombrissent ; à droite, elles s'amincissent "
                                                            "(jusqu'au téléphone). L'effet se cumule à chaque répétition."), accent, true),
      age      (p.getState(), IDs::age,      "Age",      fr ("Usure : wow & flutter, saturation de bande, perte d'aigus et léger souffle. "
                                                            "Chaque répétition est un peu plus usée que la précédente."), accent),
      width    (p.getState(), IDs::width,    "Width",    fr ("Largeur des répétitions : 0 % = mono, 100 % = normal, 150 % = plus large."), accent),
      msFocus  (p.getState(), IDs::msFocus,  "M/S Focus",fr ("-100 : seuls les échos du centre (Mid). +100 : seuls les échos des côtés "
                                                            "(Side, larges, disparaissent en mono). 0 : les deux."), accent, true),
      mix      (p.getState(), IDs::mix,      "Mix",      fr ("Dosage sec / répétitions. Jusqu'à 50 % le son sec reste à plein niveau."), accent)
{
    for (auto* c : std::initializer_list<juce::Component*> { &display, &modes, &drawerButton, &timeMs, &timeDiv, &feedback,
                                                             &tone, &age, &width, &msFocus, &mix })
        addAndMakeVisible (c);

    display.setTooltip (fr ("Poignée : glisser à l'horizontale = temps, à la verticale = feedback. "
                            "Maj + glisser = réglage fin. Double-clic = valeurs par défaut. "
                            "Clic sur l'étiquette en haut à gauche : Sync / ms."));

    addAndMakeVisible (drawerHolder);
    drawerHolder.setInterceptsMouseClicks (false, true);
    drawerHolder.addChildComponent (drawer);

    drawerButton.setClickingTogglesState (true);
    drawerButton.setToggleState (proc.drawerOpen.load(), juce::dontSendNotification);
    drawerButton.setTooltip (fr ("Réglages secondaires : Offset, Ducking, Time change, Ping-pong start, Output, Bypass, RND."));
    drawerButton.onClick = [this] { proc.drawerOpen = drawerButton.getToggleState(); };
    drawerPos = proc.drawerOpen.load() ? 1.0f : 0.0f;
}

void CCBDelayEditor::Content::paint (juce::Graphics& g)
{
    L::drawBackground (g, getLocalBounds().toFloat());

    // En-tete
    g.setFont (L::titleFont (30.0f));
    g.setColour (accent);
    g.drawText ("CCB", juce::Rectangle<float> (20.0f, 8.0f, 80.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::text);
    g.drawText ("// DELAY", juce::Rectangle<float> (88.0f, 8.0f, 200.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (L::monoFont (14.0f));
    g.drawText ("worn tape echo", juce::Rectangle<float> (236.0f, 16.0f, 200.0f, 28.0f), juce::Justification::centredLeft);
    g.drawText ("v" JucePlugin_VersionString, juce::Rectangle<float> (440.0f, 16.0f, 90.0f, 28.0f), juce::Justification::centredLeft);

    // Rangee de potards
    g.setColour (col::panel.withAlpha (0.55f));
    g.fillRoundedRectangle (knobPanel, 6.0f);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (knobPanel, 6.0f, 1.0f);

    g.setColour (col::dim);
    g.setFont (L::monoFont (13.0f));
    g.drawText (footer, juce::Rectangle<float> (20.0f, H - 22.0f, W - 40.0f, 20.0f), juce::Justification::centredLeft);
}

void CCBDelayEditor::Content::layoutDrawer()
{
    const int x = drawerHolder.getWidth() - juce::roundToInt ((float) drawerWidth * drawerPos);
    drawer.setBounds (x, 0, drawerWidth, drawerHolder.getHeight());
    drawer.setVisible (drawerPos > 0.001f);
}

void CCBDelayEditor::Content::resized()
{
    modes.setBounds (590, 12, 330, 34);
    drawerButton.setBounds ((int) W - 64, 12, 48, 34);

    display.setBounds (screenBounds);
    drawerHolder.setBounds (screenBounds);
    layoutDrawer();

    knobPanel = { 16.0f, 446.0f, W - 32.0f, 128.0f };
    auto row = knobPanel.reduced (10.0f, 8.0f).toNearestInt();
    const int w = row.getWidth() / 6;
    auto cell = [&] { return row.removeFromLeft (w).reduced (8, 0); };
    const auto c0 = cell();
    timeMs.setBounds (c0);
    timeDiv.setBounds (c0);
    feedback.setBounds (cell());
    tone.setBounds (cell());
    age.setBounds (cell());
    const auto c4 = cell();
    width.setBounds (c4);
    msFocus.setBounds (c4);
    mix.setBounds (row.reduced (8, 0));
}

//==============================================================================
CCBDelayEditor::CCBDelayEditor (CCBDelayProcessor& p)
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

    timerCallback();
    startTimerHz (60);
}

CCBDelayEditor::~CCBDelayEditor()
{
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void CCBDelayEditor::resized()
{
    const float scale = (float) getWidth() / W;
    content.setTransform (juce::AffineTransform::scale (scale));
    if (! ready)
        return;
    proc.uiWidth  = getWidth();
    proc.uiHeight = getHeight();
}

void CCBDelayEditor::setDrawerOpenImmediately (bool open)
{
    proc.drawerOpen = open;
    content.drawerButton.setToggleState (open, juce::dontSendNotification);
    content.drawerPos = open ? 1.0f : 0.0f;
    content.layoutDrawer();
    timerCallback();
}

void CCBDelayEditor::timerCallback()
{
    auto& st = proc.getState();

    // Un seul potard visible a la fois : Time (ms ou division), Width ou M/S Focus
    const bool sync = st.getRawParameterValue (IDs::sync)->load() > 0.5f;
    const bool ms = juce::roundToInt (st.getRawParameterValue (IDs::mode)->load()) == (int) Dly::Mode::midSide;
    content.timeDiv.setVisible (sync);
    content.timeMs.setVisible (! sync);
    content.msFocus.setVisible (ms);
    content.width.setVisible (! ms);

    // Tiroir anime
    const float goal = proc.drawerOpen.load() ? 1.0f : 0.0f;
    if (content.drawerButton.getToggleState() != (goal > 0.5f))
        content.drawerButton.setToggleState (goal > 0.5f, juce::dontSendNotification);
    if (std::abs (content.drawerPos - goal) > 0.001f)
    {
        content.drawerPos += (goal - content.drawerPos) * 0.25f;
        if (std::abs (content.drawerPos - goal) < 0.01f) content.drawerPos = goal;
        content.layoutDrawer();
    }

    // Pied de page
    const double sr = proc.getSampleRate();
    juce::String f = fr ("latence 0 éch.");
    if (sr > 0.0)
        f << "  //  " << juce::String (sr / 1000.0, 1) << " kHz";
    f << "  //  tempo " << juce::String (proc.getDelay().getTempo(), 1)
      << (proc.hasHostTempo() ? fr (" BPM (hôte)") : fr (" BPM (défaut)"));
    f << fr ("  //  double-clic = défaut  //  Maj + glisser = réglage fin");
    if (f != content.footer)
    {
        content.footer = f;
        content.repaint (0, (int) H - 26, (int) W, 26);
    }
}
