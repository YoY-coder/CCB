#include "PluginEditor.h"

namespace
{
    using IDs = ccb::CompProcessor::IDs;
    namespace col = ccb::colours;

    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    constexpr float W = (float) CCBCompProcessor::baseWidth;
    constexpr float H = (float) CCBCompProcessor::baseHeight;

    const auto accent = col::amber;

    const char* modelText[3] = {
        "Cellule optique, feedback.\nGenou très doux, ~4:1 max.\nRelease en 2 temps + mémoire.\nCouleur : tube, paires.",
        "VCA feedforward, ratio exact.\nPeak ↔ RMS, genou, auto rel.\nCouleur : transfo, punch.",
        "FET feedback, attaque éclair.\n4/8/12/20 + All Buttons.\nCouleur : grain, impaires,\nprésence médium."
    };
}

//==============================================================================
FetRatioButtons::FetRatioButtons (juce::AudioProcessorValueTreeState& state, juce::Colour accentColour)
{
    const float values[] = { 4.0f, 8.0f, 12.0f, 20.0f };
    for (int i = 0; i < 4; ++i)
    {
        auto* b = buttons.add (new juce::TextButton (juce::String ((int) values[i])));
        b->setColour (juce::TextButton::buttonOnColourId, accentColour);
        b->setTooltip (fr ("Ratio du FET, cranté comme les boutons d'un 1176."));
        const float v = values[i];
        b->onClick = [this, v] { if (ratioAtt != nullptr) ratioAtt->setValueAsCompleteGesture (v); };
        addAndMakeVisible (b);
    }
    ratioAtt = std::make_unique<juce::ParameterAttachment> (*state.getParameter (IDs::ratio),
                                                            [this] (float v) { ratio = v; refresh(); });
    abmAtt = std::make_unique<juce::ParameterAttachment> (*state.getParameter (IDs::allButtons),
                                                          [this] (float v) { abm = v > 0.5f; refresh(); });
    ratioAtt->sendInitialUpdate();
    abmAtt->sendInitialUpdate();
}

void FetRatioButtons::refresh()
{
    const float step = ccb::CompProcessor::fetRatio (ratio);
    const float values[] = { 4.0f, 8.0f, 12.0f, 20.0f };
    for (int i = 0; i < 4; ++i)
        buttons[i]->setToggleState (abm || juce::exactlyEqual (values[i], step), juce::dontSendNotification);
    repaint();
}

void FetRatioButtons::paint (juce::Graphics& g)
{
    g.setColour (col::dim);
    g.setFont (ccb::CCBLookAndFeel::titleFont (12.5f));
    g.drawText (abm ? "RATIO : ALL" : "RATIO", getLocalBounds().removeFromBottom (20), juce::Justification::centred);
}

void FetRatioButtons::resized()
{
    auto a = getLocalBounds().reduced (6, 8);
    a.removeFromBottom (16);
    const int w = a.getWidth() / 2, h = a.getHeight() / 2;
    for (int i = 0; i < 4; ++i)
        buttons[i]->setBounds (juce::Rectangle<int> (a.getX() + (i % 2) * w, a.getY() + (i / 2) * h, w, h).reduced (3));
}

//==============================================================================
CCBCompEditor::Content::Content (CCBCompProcessor& p)
    : proc (p),
      model (p.getState(), IDs::mode, fr ("Modèle"), { "OPTO", "VCA", "FET" },
             fr ("Trois compresseurs très différents. Le changement se fait par un fondu de 30 ms, sans clic."), accent),
      meterSource (p.getState(), CCBCompProcessor::meterSourceID, fr ("Vu-mètre"), { "GR", "IN", "OUT" },
                   fr ("Ce que montre l'aiguille : réduction de gain, niveau d'entrée ou de sortie."), accent),
      vu ({ [&p] { return p.getComp().getGainReductionDb(); },
            [&p] { return p.getComp().getInputLevelDb(); },
            [&p] { return p.getComp().getOutputLevelDb(); },
            [&p] { return (int) p.getState().getRawParameterValue (CCBCompProcessor::meterSourceID)->load(); },
            [&p] { return p.getState().getRawParameterValue (IDs::bypass)->load() < 0.5f; } }, accent),
      history ({ [&p] { return p.getComp().getGainReductionDb(); },
                 [&p] { return p.getComp().getInputLevelDb(); } }, accent),
      threshold (p.getState(), IDs::threshold, "Threshold", fr ("Seuil à partir duquel la compression agit (-60 à 0 dB)."), accent),
      ratio     (p.getState(), IDs::ratio,     "Ratio",     fr ("Force de la compression. En Opto, plafonné à ~4:1 (affiché ≈)."), accent),
      attack    (p.getState(), IDs::attack,    "Attack",
                 fr ("Vitesse de réaction. VCA : 0.1 à 100 ms. FET : 20 µs à 1 ms (courbe 1176). "
                     "Opto : échelle autour de ~10 ms, plus lent <-> plus rapide."), accent),
      release   (p.getState(), IDs::release,   "Release",
                 fr ("Vitesse de relâchement. VCA : 10 ms à 2 s. FET : 50 ms à 1.1 s. "
                     "Opto : 1re phase affichée (~60 ms), puis phase lente de 0.5 à 5 s selon l'historique."), accent),
      knee      (p.getState(), IDs::knee,      "Knee",   fr ("Douceur de l'entrée en compression (VCA). Fixe en Opto et FET."), accent),
      detect    (p.getState(), IDs::detect,    "Detect", fr ("Détection Peak (nerveuse) <-> RMS (plus musicale). VCA uniquement."), accent),
      fetRatio  (p.getState(), accent),
      autoRelease (p.getState(), IDs::autoRelease, "AUTO REL",
                   fr ("Release automatique dépendant du programme : rapide sur les transitoires, lent sur les sons tenus (VCA)."), accent),
      allButtons  (p.getState(), IDs::allButtons, "ALL BUTTONS",
                   fr ("Mode « tous les boutons enfoncés » du FET : ratio extrême, genou bizarre, distorsion et pompage agressifs."),
                   col::magenta),
      scHpf (p.getState(), IDs::scHpf,      "SC HPF", fr ("Filtre passe-haut sur la détection : le grave ne fait plus tout pomper."), accent),
      link  (p.getState(), IDs::stereoLink, "Link",   fr ("0 % : gauche et droite compressés séparément. 100 % : détection liée, image stable."), accent),
      color  (p.getState(), IDs::color,  "Color",  fr ("Dose la saturation propre au modèle. 0 = quasi propre, 100 % = bien coloré."), accent),
      makeup (p.getState(), IDs::makeup, "Makeup", fr ("Gain de compensation manuel (0 à +24 dB)."), accent),
      mix    (p.getState(), IDs::mix,    "Mix",    fr ("Compression parallèle : dosage entre le son d'origine et le son compressé."), accent),
      output (p.getState(), IDs::output, "Output", fr ("Volume de sortie (-24 à +12 dB)."), accent),
      autoMakeup (p.getState(), IDs::autoMakeup, "AUTO MAKEUP",
                  fr ("Compensation automatique estimée d'après Threshold et Ratio. S'ajoute au Makeup."), accent),
      bypass (p.getState(), IDs::bypass, "BYPASS", fr ("Contourne l'effet, sans clic."), col::magenta),
      amount (p.getState(), CCBCompProcessor::rndAmountID, "Amount",
              fr ("Ampleur du RND : faible = petites variations, 100 % = tirage complet. All Buttons seulement au-delà de 70 %."),
              col::magenta, false, ccb::CCBKnob::Style::linear)
{
    for (auto* c : std::initializer_list<juce::Component*> { &model, &meterSource, &vu, &history, &threshold, &ratio, &attack,
                                                             &release, &knee, &detect, &fetRatio, &autoRelease, &allButtons,
                                                             &scHpf, &link, &color, &makeup, &mix, &output, &autoMakeup,
                                                             &bypass, &rnd, &amount })
        addAndMakeVisible (c);

    ccb::CompProcessor::addRandomRanges (randomizer);
    rnd.setColour (juce::TextButton::buttonOnColourId, col::magenta);
    rnd.setTooltip (fr ("Tire de nouveaux réglages dans des plages musicales (le modèle peut changer). "
                        "Output, Bypass, Auto Makeup, Makeup et Link ne bougent jamais."));
    rnd.onClick = [this]
    {
        const float a = proc.getState().getRawParameterValue (CCBCompProcessor::rndAmountID)->load() * 0.01f;
        randomizer.randomize (proc.getState(), a, rng);
    };

    modeAtt = std::make_unique<juce::ParameterAttachment> (*p.getState().getParameter (IDs::mode),
                                                           [this] (float v) { updateForMode (juce::roundToInt (v)); });
    modeAtt->sendInitialUpdate();
}

void CCBCompEditor::Content::updateForMode (int m)
{
    mode = juce::jlimit (0, 2, m);
    const bool isOpto = mode == 0, isVca = mode == 1, isFet = mode == 2;
    juce::ignoreUnused (isOpto);

    // Inactifs : grises mais gardent leur valeur
    knee.setEnabled (isVca);
    detect.setEnabled (isVca);
    autoRelease.setEnabled (isVca);

    // FET : boutons de ratio crantes et All Buttons a la place du potard
    ratio.setVisible (! isFet);
    fetRatio.setVisible (isFet);
    allButtons.setVisible (isFet);

    // Les textes d'Attack / Release / Ratio dependent du modele
    for (auto* k : { &attack, &release, &ratio })
        k->repaint();
    repaint (modelPanel.toNearestInt());
}

void CCBCompEditor::Content::paint (juce::Graphics& g)
{
    using L = ccb::CCBLookAndFeel;
    L::drawBackground (g, getLocalBounds().toFloat());

    // En-tete
    g.setFont (L::titleFont (30.0f));
    g.setColour (accent);
    g.drawText ("CCB", juce::Rectangle<float> (24.0f, 14.0f, 80.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::text);
    g.drawText ("// COMP", juce::Rectangle<float> (92.0f, 14.0f, 200.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (L::monoFont (14.0f));
    g.drawText ("glue & breath unit", juce::Rectangle<float> (240.0f, 22.0f, 260.0f, 28.0f), juce::Justification::centredLeft);
    g.drawText ("v" JucePlugin_VersionString, juce::Rectangle<float> (W - 124.0f, 22.0f, 100.0f, 28.0f), juce::Justification::centredRight);

    L::drawPanel (g, modelPanel, "Machine", accent);
    L::drawPanel (g, dynPanel, "Dynamique", accent);
    L::drawPanel (g, scPanel, fr ("Sidechain / Stéréo"), accent);
    L::drawPanel (g, outPanel, "Sortie", accent);

    // Caractere du modele courant
    g.setColour (col::text.withAlpha (0.75f));
    g.setFont (L::monoFont (13.0f));
    auto t = modelPanel.withTrimmedTop (112.0f).withHeight (80.0f).reduced (16.0f, 0.0f);
    g.drawFittedText (juce::String::fromUTF8 (modelText[mode]), t.toNearestInt(), juce::Justification::topLeft, 5, 1.0f);

    g.setColour (col::dim);
    g.setFont (L::monoFont (13.0f));
    g.drawText (footer, juce::Rectangle<float> (24.0f, H - 24.0f, W - 48.0f, 20.0f), juce::Justification::centredLeft);
}

void CCBCompEditor::Content::resized()
{
    // --- Bandeau du haut : modele | vu-metre | historique -------------------
    const float top = 64.0f, topH = 262.0f;
    modelPanel = { 16.0f, top, 232.0f, topH };
    vu.setBounds (260, (int) top, 468, (int) topH);
    history.setBounds (740, (int) top, (int) W - 756, (int) topH);
    {
        auto a = modelPanel.withTrimmedTop (36.0f).reduced (14.0f, 4.0f).toNearestInt();
        model.setBounds (a.removeFromTop (56));
        a.removeFromTop (88);
        meterSource.setBounds (a.removeFromTop (52));
    }

    // --- Trois sections ----------------------------------------------------
    const float y = top + topH + 12.0f, h = H - y - 30.0f, gap = 12.0f;
    dynPanel = { 16.0f, y, 560.0f, h };
    scPanel  = { dynPanel.getRight() + gap, y, 168.0f, h };
    outPanel = { scPanel.getRight() + gap, y, W - 16.0f - (scPanel.getRight() + gap), h };

    auto inner = [] (juce::Rectangle<float> r) { return r.withTrimmedTop (36.0f).reduced (12.0f, 6.0f).toNearestInt(); };

    // Dynamique : Threshold, Ratio, Attack, Release / Knee, Detect, Auto Rel, All Buttons
    {
        auto a = inner (dynPanel);
        auto r1 = a.removeFromTop (136);
        const int w = r1.getWidth() / 4;
        threshold.setBounds (r1.removeFromLeft (w).reduced (8, 0));
        auto ratioArea = r1.removeFromLeft (w);
        ratio.setBounds (ratioArea.reduced (8, 0));
        fetRatio.setBounds (ratioArea);
        attack.setBounds (r1.removeFromLeft (w).reduced (8, 0));
        release.setBounds (r1.reduced (8, 0));
        a.removeFromTop (10);
        auto r2 = a.removeFromTop (124);
        knee.setBounds (r2.removeFromLeft (w).reduced (14, 0));
        detect.setBounds (r2.removeFromLeft (w).reduced (14, 0));
        auto toggles = r2.reduced (18, 18);
        autoRelease.setBounds (toggles.removeFromTop (38));
        toggles.removeFromTop (12);
        allButtons.setBounds (toggles.removeFromTop (38));
    }

    // Sidechain / Stereo
    {
        auto a = inner (scPanel);
        scHpf.setBounds (a.removeFromTop (136).reduced (14, 0));
        a.removeFromTop (10);
        link.setBounds (a.removeFromTop (124).reduced (18, 0));
    }

    // Sortie : Color, Makeup, Mix, Output / Auto Makeup, Bypass / RND + Amount
    {
        auto a = inner (outPanel);
        auto r1 = a.removeFromTop (112);
        const int w = r1.getWidth() / 4;
        color.setBounds (r1.removeFromLeft (w).reduced (3, 0));
        makeup.setBounds (r1.removeFromLeft (w).reduced (3, 0));
        mix.setBounds (r1.removeFromLeft (w).reduced (3, 0));
        output.setBounds (r1.reduced (3, 0));
        a.removeFromTop (22);
        auto r2 = a.removeFromTop (38);
        autoMakeup.setBounds (r2.removeFromLeft (r2.getWidth() * 3 / 5).reduced (4, 0));
        bypass.setBounds (r2.reduced (4, 0));
        a.removeFromTop (22);
        auto r3 = a.removeFromTop (44);
        rnd.setBounds (r3.removeFromLeft (86).withTrimmedTop (8).reduced (4, 0));
        r3.removeFromLeft (12);
        amount.setBounds (r3);
    }
}

//==============================================================================
CCBCompEditor::CCBCompEditor (CCBCompProcessor& p)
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

    startTimerHz (4);
    timerCallback();
}

CCBCompEditor::~CCBCompEditor()
{
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void CCBCompEditor::resized()
{
    const float scale = (float) getWidth() / W;
    content.setTransform (juce::AffineTransform::scale (scale));
    if (! ready)
        return;
    proc.uiWidth  = getWidth();
    proc.uiHeight = getHeight();
}

void CCBCompEditor::advanceMeters (float seconds, int historyPoints)
{
    content.vu.advance (seconds);
    for (int i = 0; i < historyPoints; ++i)
        content.history.push();
    content.repaint();
}

void CCBCompEditor::timerCallback()
{
    const int lat = proc.getComp().getLatencySamples();
    const double sr = proc.getSampleRate();
    juce::String f = fr ("latence ") + juce::String (lat) + fr (" éch. (compensée par le DAW)");
    if (sr > 0.0)
        f << "  //  " << juce::String (sr / 1000.0, 1) << " kHz";
    f << fr ("  //  double-clic = valeur par défaut");
    if (f != content.footer)
    {
        content.footer = f;
        content.repaint (0, (int) H - 30, (int) W, 30);
    }
}
