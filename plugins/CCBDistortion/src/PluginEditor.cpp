#include "PluginEditor.h"

namespace
{
    using IDs = ccb::DistortionProcessor::IDs;
    namespace col = ccb::colours;

    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    constexpr float W = (float) CCBDistortionProcessor::baseWidth;
    constexpr float H = (float) CCBDistortionProcessor::baseHeight;

    const juce::Colour accent = col::ember;
}

//==============================================================================
CCBDistortionEditor::Content::Content (CCBDistortionProcessor& p)
    : proc (p),
      drive      (p.getState(), IDs::drive,      "Drive",
                  fr ("Gain avant la saturation (0 à +36 dB). Peu = chaleur, beaucoup = crunch."), accent),
      tight      (p.getState(), IDs::tight,      "Tight",
                  fr ("Coupe le grave AVANT la saturation pour qu'il ne bave pas. Monte-le si le bas devient boueux."), accent),
      bias       (p.getState(), IDs::bias,       "Bias",
                  fr ("Décale le signal avant la courbe : asymétrie, harmoniques paires. 0 = symétrique."), accent, true),
      mode       (p.getState(), IDs::mode,       "Mode", ccb::DistortionProcessor::modeNames(),
                  fr ("Soft : doux et rond. Tube : chaud, asymétrique. Diode : overdrive de pédale. "
                      "Fuzz : écrêtage dur. Fold : le signal se replie, métallique."), accent),
      curve      (p.getState(), p.getDistortion(), accent),
      character  (p.getState(), IDs::character,  "Character",
                  fr ("Dureté de la courbe dans le mode choisi : à gauche plus rond, à droite plus franc."), accent),
      downsample (p.getState(), IDs::downsample, "Downsample",
                  fr ("Réduit la fréquence d'échantillonnage (jusqu'à ~4 kHz) : salit le haut du spectre. Off par défaut."), accent),
      tone       (p.getState(), IDs::tone,       "Tone",
                  fr ("Plus sombre <-> plus brillant (pivot 1 kHz)."), accent, true),
      lowpass    (p.getState(), IDs::lowpass,    "Lowpass",
                  fr ("Passe-bas doux pour adoucir le grésillement. À fond (20 kHz), il disparaît."), accent),
      mix        (p.getState(), IDs::mix,        "Mix",
                  fr ("Dosage entre le son d'origine et le son saturé, sans décalage de phase."), accent),
      output     (p.getState(), IDs::output,     "Output", fr ("Volume de sortie (-24 à +12 dB)."), accent),
      autoGain   (p.getState(), IDs::autoGain,   "AUTO GAIN",
                  fr ("Compense le volume : la distorsion ajoute du grain, pas juste du niveau."), accent),
      bypass     (p.getState(), IDs::bypass,     "BYPASS", fr ("Contourne l'effet, sans clic."), col::magenta),
      oversampling (p.getState(), IDs::oversampling, "Oversampling", ccb::DistortionProcessor::oversamplingNames(),
                  fr ("Suréchantillonnage de la saturation : moins de repliement, plus de calcul. "
                      "1x : aucun délai. 2x à 8x : environ 1 à 1,5 ms de délai, compensé par le DAW."), accent),
      amount     (p.getState(), CCBDistortionProcessor::rndAmountID, "Amount",
                  fr ("Ampleur du RND : faible = petites variations autour du réglage, "
                      "100 % = tirage complet (le drive peut alors aller à fond)."),
                  col::magenta, false, ccb::CCBKnob::Style::linear)
{
    for (auto* c : std::initializer_list<juce::Component*> { &drive, &tight, &bias, &mode, &curve, &character,
                                                             &downsample, &tone, &lowpass, &mix, &output, &autoGain,
                                                             &bypass, &oversampling, &rnd, &amount })
        addAndMakeVisible (c);

    curve.setTooltip (fr ("Courbe de transfert : comment l'entrée (horizontal) devient la sortie (vertical). "
                          "Les deux points suivent le niveau réel du signal."));

    ccb::DistortionProcessor::addRandomRanges (randomizer);
    rnd.setColour (juce::TextButton::buttonOnColourId, col::magenta);
    rnd.setTooltip (fr ("Tire de nouveaux réglages dans des plages musicales (mode compris, avec fondu). "
                        "Output, Bypass, Auto Gain et Oversampling ne bougent jamais."));
    rnd.onClick = [this]
    {
        const float a = proc.getState().getRawParameterValue (CCBDistortionProcessor::rndAmountID)->load() * 0.01f;
        randomizer.randomize (proc.getState(), a, rng);
    };
}

void CCBDistortionEditor::Content::paint (juce::Graphics& g)
{
    using L = ccb::CCBLookAndFeel;
    L::drawBackground (g, getLocalBounds().toFloat());

    // En-tete (meme gabarit que CCB Tape)
    g.setFont (L::titleFont (30.0f));
    g.setColour (col::magenta);
    g.drawText ("CCB", juce::Rectangle<float> (24.0f, 14.0f, 80.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::text);
    g.drawText ("// DISTORTION", juce::Rectangle<float> (92.0f, 14.0f, 280.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (L::monoFont (14.0f));
    g.drawText ("harmonic grain unit", juce::Rectangle<float> (330.0f, 22.0f, 240.0f, 28.0f), juce::Justification::centredLeft);
    g.drawText ("v" JucePlugin_VersionString, juce::Rectangle<float> (W - 124.0f, 22.0f, 100.0f, 28.0f), juce::Justification::centredRight);

    L::drawPanel (g, inPanel,  fr ("ENTRÉE"), accent);
    L::drawPanel (g, satPanel, "Saturation", accent);
    L::drawPanel (g, outPanel, "Sortie", accent);

    g.setColour (col::dim);
    g.setFont (L::monoFont (13.0f));
    g.drawText (fr ("tight → bias → courbe"), inPanel.withTrimmedTop (inPanel.getHeight() - 34.0f),
                juce::Justification::centred);
    g.drawText (footer, juce::Rectangle<float> (24.0f, H - 24.0f, W - 48.0f, 20.0f), juce::Justification::centredLeft);
}

void CCBDistortionEditor::Content::resized()
{
    const float top = 68.0f, height = H - top - 30.0f, gap = 12.0f;
    const float inW = 230.0f, satW = 404.0f, outW = W - 32.0f - 2.0f * gap - inW - satW;
    inPanel  = { 16.0f, top, inW, height };
    satPanel = { inPanel.getRight() + gap, top, satW, height };
    outPanel = { satPanel.getRight() + gap, top, outW, height };

    auto inner = [] (juce::Rectangle<float> r) { return r.withTrimmedTop (36.0f).reduced (14.0f, 6.0f).toNearestInt(); };

    // Entree : gros Drive, puis Tight et Bias
    {
        auto a = inner (inPanel);
        drive.setBounds (a.removeFromTop (200).reduced (10, 0));
        a.removeFromTop (30);
        auto row = a.removeFromTop (128);
        const int w = row.getWidth() / 2;
        tight.setBounds (row.removeFromLeft (w).reduced (6, 0));
        bias.setBounds (row.reduced (6, 0));
    }

    // Saturation : mode, ecran de courbe, character
    {
        auto a = inner (satPanel);
        mode.setBounds (a.removeFromTop (52));
        a.removeFromTop (10);
        curve.setBounds (a.removeFromTop (260));
        a.removeFromTop (6);
        character.setBounds (a.withSizeKeepingCentre (120, a.getHeight()));
    }

    // Sortie : 3 potards, 2 potards, auto gain + bypass, oversampling, RND + amount
    {
        auto a = inner (outPanel);
        auto row = a.removeFromTop (104);
        const int w = row.getWidth() / 3;
        downsample.setBounds (row.removeFromLeft (w).reduced (3, 0));
        tone.setBounds (row.removeFromLeft (w).reduced (3, 0));
        lowpass.setBounds (row.reduced (3, 0));
        a.removeFromTop (6);
        auto row2 = a.removeFromTop (104).withSizeKeepingCentre (2 * w, 104);
        mix.setBounds (row2.removeFromLeft (w).reduced (3, 0));
        output.setBounds (row2.reduced (3, 0));
        a.removeFromTop (12);
        auto r3 = a.removeFromTop (32);
        autoGain.setBounds (r3.removeFromLeft (r3.getWidth() / 2).reduced (4, 0));
        bypass.setBounds (r3.reduced (4, 0));
        a.removeFromTop (10);
        oversampling.setBounds (a.removeFromTop (52));
        a.removeFromTop (14);
        auto r4 = a.removeFromTop (44);
        rnd.setBounds (r4.removeFromLeft (86).withTrimmedTop (8).reduced (2, 0));
        r4.removeFromLeft (14);
        amount.setBounds (r4);
    }
}

//==============================================================================
CCBDistortionEditor::CCBDistortionEditor (CCBDistortionProcessor& p)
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

CCBDistortionEditor::~CCBDistortionEditor()
{
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void CCBDistortionEditor::resized()
{
    const float scale = (float) getWidth() / W;
    content.setTransform (juce::AffineTransform::scale (scale));
    if (! ready)
        return;
    proc.uiWidth  = getWidth();
    proc.uiHeight = getHeight();
}

void CCBDistortionEditor::timerCallback()
{
    const int lat = proc.getDistortion().getLatencySamples();
    const double sr = proc.getSampleRate();
    juce::String f = fr ("latence ") + juce::String (lat) + fr (" éch.");
    if (sr > 0.0)
        f << "  //  " << juce::String (sr / 1000.0, 1) << " kHz";
    f << fr ("  //  double-clic = valeur par défaut");
    if (f != content.footer)
    {
        content.footer = f;
        content.repaint (0, (int) H - 30, (int) W, 30);
    }
}
