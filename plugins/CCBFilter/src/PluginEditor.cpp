#include "PluginEditor.h"

namespace
{
    using IDs = ccb::FilterProcessor::IDs;
    namespace col = ccb::colours;

    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    constexpr float W = (float) CCBFilterProcessor::baseWidth;
    constexpr float H = (float) CCBFilterProcessor::baseHeight;

    ccb::CCBFilterDisplay::Source displaySource (CCBFilterProcessor& p)
    {
        ccb::CCBFilterDisplay::Source s;
        s.readAnalyzer   = [&p] (float* d, int n) { return p.getFilter().readAnalyzer (d, n); };
        s.drift          = [&p] (int f, int c) { return p.getFilter().getDriftOctaves (f, c); };
        s.hostRate       = [&p] { return p.getFilter().getHostRate(); };
        s.processingRate = [&p] { return p.getFilter().getProcessingRate(); };
        s.analyzerParamID = CCBFilterProcessor::analyzerID;
        return s;
    }
}

//==============================================================================
CCBFilterEditor::Content::Content (CCBFilterProcessor& p)
    : proc (p),
      display (p.getState(), displaySource (p)),
      hpOn    (p.getState(), IDs::hpOn, "ON", fr ("Allume / coupe le coupe-bas (HP), sans clic."), col::violet),
      hpFreq  (p.getState(), IDs::hpFreq,  "Freq",  fr ("Fréquence de coupure du coupe-bas : 10 Hz à 20 kHz."), col::violet),
      hpRes   (p.getState(), IDs::hpRes,   "Res",   fr ("Résonance du coupe-bas : un pic qui chante sur la coupure. 100 % = juste avant l'auto-oscillation."), col::violet),
      hpSlope (p.getState(), IDs::hpSlope, "Slope", fr ("Pente continue, de 6 à 72 dB/oct (18, 27, 41... tout est possible)."), col::violet),
      lpOn    (p.getState(), IDs::lpOn, "ON", fr ("Allume / coupe le coupe-haut (LP), sans clic."), col::magenta),
      lpFreq  (p.getState(), IDs::lpFreq,  "Freq",  fr ("Fréquence de coupure du coupe-haut : 20 Hz à 22 kHz."), col::magenta),
      lpRes   (p.getState(), IDs::lpRes,   "Res",   fr ("Résonance du coupe-haut : un pic qui chante sur la coupure. 100 % = juste avant l'auto-oscillation."), col::magenta),
      lpSlope (p.getState(), IDs::lpSlope, "Slope", fr ("Pente continue, de 6 à 72 dB/oct (18, 27, 41... tout est possible)."), col::magenta),
      mode    (p.getState(), IDs::mode, "Mode", { "Ladder", "Diode", "Clean" },
               fr ("Ladder : rond et chaud, la résonance chante. Diode : acide, nasillard, mordant. "
                   "Clean : découpe propre, sans saturation. Passage en fondu de 20 ms."), col::violet),
      drive   (p.getState(), IDs::drive,   "Drive",    fr ("Pousse le signal dans les filtres (jusqu'à +24 dB) : plus de grain et de vie. Sans effet en Clean."), col::violet),
      resComp (p.getState(), IDs::resComp, "Res Comp", fr ("Garde le grave quand la résonance monte. 0 % = ladder brut : le reste du son s'efface sous le pic."), col::violet),
      drift   (p.getState(), IDs::drift,   "Drift",    fr ("Instabilité analogique : les coupures dérivent lentement, différemment à gauche et à droite."), col::violet),
      spread  (p.getState(), IDs::spread,  "Spread",   fr ("Écarte les coupures gauche / droite (jusqu'à une demi-octave chacune) : élargit l'image."), col::violet, true),
      autoGain (p.getState(), IDs::autoGain, "AUTO GAIN", fr ("Compense le volume : monter le Drive colore sans juste faire monter le niveau."), col::violet),
      mix     (p.getState(), IDs::mix,    "Mix",    fr ("Dosage entre le son d'origine et le son filtré."), col::violet),
      output  (p.getState(), IDs::output, "Output", fr ("Volume de sortie (-24 à +12 dB)."), col::violet),
      oversampling (p.getState(), IDs::oversampling, "Oversampling", { "1x", "2x", "4x" },
                fr ("Suréchantillonnage des filtres saturés : moins de repliement, plus de calcul. "
                    "1x : aucun délai. 2x et 4x : environ 1 ms de délai, compensé par le DAW."), col::violet),
      bypass  (p.getState(), IDs::bypass, "BYPASS", fr ("Contourne l'effet, sans clic."), col::magenta),
      analyzer (p.getState(), CCBFilterProcessor::analyzerID, "FFT", fr ("Analyseur de spectre de la sortie, derrière la courbe."), col::acid),
      amount  (p.getState(), CCBFilterProcessor::rndAmountID, "Amount",
               fr ("Ampleur du RND : faible = petites variations autour du réglage, 100 % = tirage complet "
                   "(seul cas où le HP peut dépasser 1 kHz et le LP descendre sous 800 Hz)."),
               col::magenta, false, ccb::CCBKnob::Style::linear)
{
    for (auto* c : std::initializer_list<juce::Component*> { &display, &hpOn, &hpFreq, &hpRes, &hpSlope, &lpOn, &lpFreq,
                                                             &lpRes, &lpSlope, &mode, &drive, &resComp, &drift, &spread,
                                                             &autoGain, &mix, &output, &oversampling, &bypass, &analyzer,
                                                             &rnd, &amount })
        addAndMakeVisible (c);

    ccb::FilterProcessor::addRandomRanges (randomizer);
    rnd.setColour (juce::TextButton::buttonOnColourId, col::magenta);
    rnd.setTooltip (fr ("Tire de nouveaux réglages dans des plages musicales. Output, Bypass, Auto Gain "
                        "et Oversampling ne bougent jamais."));
    rnd.onClick = [this]
    {
        const float a = proc.getState().getRawParameterValue (CCBFilterProcessor::rndAmountID)->load() * 0.01f;
        randomizer.randomize (proc.getState(), a, rng);
    };
}

void CCBFilterEditor::Content::paint (juce::Graphics& g)
{
    using L = ccb::CCBLookAndFeel;
    L::drawBackground (g, getLocalBounds().toFloat());

    // En-tete
    g.setFont (L::titleFont (30.0f));
    g.setColour (col::violet);
    g.drawText ("CCB", juce::Rectangle<float> (24.0f, 12.0f, 80.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::text);
    g.drawText ("// FILTER", juce::Rectangle<float> (92.0f, 12.0f, 200.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (L::monoFont (14.0f));
    g.drawText ("frequency erosion unit", juce::Rectangle<float> (258.0f, 20.0f, 260.0f, 28.0f), juce::Justification::centredLeft);
    g.drawText ("v" JucePlugin_VersionString, juce::Rectangle<float> (W - 124.0f, 20.0f, 100.0f, 28.0f), juce::Justification::centredRight);

    L::drawPanel (g, hpPanel,   "Coupe-bas  HP", col::violet);
    L::drawPanel (g, lpPanel,   "Coupe-haut  LP", col::magenta);
    L::drawPanel (g, charPanel, fr ("CARACTÈRE"), col::violet);
    L::drawPanel (g, outPanel,  "Sortie", col::magenta);

    g.setColour (col::dim);
    g.setFont (L::monoFont (13.0f));
    g.drawText (footer, juce::Rectangle<float> (24.0f, H - 24.0f, W - 48.0f, 20.0f), juce::Justification::centredLeft);
}

void CCBFilterEditor::Content::resized()
{
    display.setBounds (16, 60, (int) W - 32, 282);

    const float gap = 12.0f;
    const float top = 354.0f, rowH = 196.0f;
    const float filtW = 300.0f;
    hpPanel   = { 16.0f, top, filtW, rowH };
    lpPanel   = { 16.0f + filtW + gap, top, filtW, rowH };
    charPanel = { 16.0f + 2.0f * (filtW + gap), top, W - 32.0f - 2.0f * (filtW + gap), rowH };
    outPanel  = { 16.0f, top + rowH + gap, W - 32.0f, H - 30.0f - (top + rowH + gap) };

    auto inner = [] (juce::Rectangle<float> r) { return r.withTrimmedTop (34.0f).reduced (12.0f, 6.0f).toNearestInt(); };
    auto onButton = [] (juce::Rectangle<float> r) { return juce::Rectangle<int> ((int) r.getRight() - 70, (int) r.getY() + 5, 58, 22); };

    // Filtres : On dans l'en-tete, 3 potards
    for (auto* set : { &hpPanel, &lpPanel })
    {
        const bool isHp = set == &hpPanel;
        (isHp ? hpOn : lpOn).setBounds (onButton (*set));
        auto a = inner (*set);
        const int w = a.getWidth() / 3;
        auto row = a.withSizeKeepingCentre (a.getWidth(), juce::jmin (a.getHeight(), 132));
        (isHp ? hpFreq : lpFreq).setBounds (row.removeFromLeft (w).reduced (4, 0));
        (isHp ? hpRes : lpRes).setBounds (row.removeFromLeft (w).reduced (4, 0));
        (isHp ? hpSlope : lpSlope).setBounds (row.reduced (4, 0));
    }

    // Caractere : mode en haut, 4 potards
    {
        auto a = inner (charPanel);
        mode.setBounds (a.removeFromTop (50).withTrimmedRight (a.getWidth() / 4));
        a.removeFromTop (6);
        const int w = a.getWidth() / 4;
        drive.setBounds (a.removeFromLeft (w).reduced (6, 0));
        resComp.setBounds (a.removeFromLeft (w).reduced (6, 0));
        drift.setBounds (a.removeFromLeft (w).reduced (6, 0));
        spread.setBounds (a.reduced (6, 0));
    }

    // Sortie : une ligne
    {
        auto a = inner (outPanel);
        mix.setBounds (a.removeFromLeft (92).reduced (2, 0));
        output.setBounds (a.removeFromLeft (92).reduced (2, 0));
        a.removeFromLeft (16);
        auto col1 = a.removeFromLeft (150);
        autoGain.setBounds (col1.withSizeKeepingCentre (140, 32));
        a.removeFromLeft (16);
        oversampling.setBounds (a.removeFromLeft (190).withSizeKeepingCentre (190, 52));
        a.removeFromLeft (20);
        auto col3 = a.removeFromLeft (196).withSizeKeepingCentre (196, 32);
        bypass.setBounds (col3.removeFromLeft (96));
        col3.removeFromLeft (8);
        analyzer.setBounds (col3);
        a.removeFromLeft (24);
        auto col4 = a.withSizeKeepingCentre (a.getWidth(), 44);
        rnd.setBounds (col4.removeFromLeft (80).withTrimmedTop (8).reduced (2, 0));
        col4.removeFromLeft (14);
        amount.setBounds (col4);
    }
}

//==============================================================================
CCBFilterEditor::CCBFilterEditor (CCBFilterProcessor& p)
    : AudioProcessorEditor (p), proc (p), content (p)
{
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

CCBFilterEditor::~CCBFilterEditor()
{
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void CCBFilterEditor::resized()
{
    const float scale = (float) getWidth() / W;
    content.setTransform (juce::AffineTransform::scale (scale));
    if (! ready)
        return;
    proc.uiWidth  = getWidth();
    proc.uiHeight = getHeight();
}

void CCBFilterEditor::timerCallback()
{
    const int lat = proc.getFilter().getLatencySamples();
    const double sr = proc.getSampleRate();
    juce::String f = fr ("latence ") + juce::String (lat) + fr (" éch.");
    if (sr > 0.0)
        f << "  //  " << juce::String (sr / 1000.0, 1) << " kHz";
    f << fr ("  //  nœuds : glisser = fréquence / résonance, molette = pente, clic droit = on/off  //  double-clic = défaut");
    if (f != content.footer)
    {
        content.footer = f;
        content.repaint (0, (int) H - 30, (int) W, 30);
    }
}
