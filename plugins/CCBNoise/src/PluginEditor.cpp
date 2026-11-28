#include "PluginEditor.h"

namespace
{
    using Noise = ccb::NoiseProcessor;
    using IDs = Noise::IDs;
    namespace col = ccb::colours;

    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    constexpr float W = (float) CCBNoiseProcessor::baseWidth;
    constexpr float H = (float) CCBNoiseProcessor::baseHeight;

    const juce::Colour accent = col::phosphor;

    juce::String typeTooltip()
    {
        return fr ("Type de bruit. Flèches = suivant / précédent, clic sur le nom = liste, molette = défiler.\n"
                   "Vinyl : crackle, pops, souffle de surface, rumble. Tape Hiss : souffle de bande. "
                   "Cassette : souffle sombre + mécanique. Hum : ronflement secteur. Radio : statique AM. "
                   "Digital : vieux convertisseur. White / Pink / Brown : bruits classiques.");
    }
}

//==============================================================================
CCBNoiseEditor::SlotCard::SlotCard (CCBNoiseProcessor& p, int slotIndex)
    : index (slotIndex),
      on        (p.getState(), Noise::slotIDs (slotIndex).on, "ON", fr ("Active ou coupe ce slot (sans clic)."), accent),
      type      (p.getState(), Noise::slotIDs (slotIndex).type, "Type", typeTooltip(), accent),
      icon      ({ [&p, slotIndex] { return (int) p.getState().getRawParameterValue (Noise::slotIDs (slotIndex).type)->load(); },
                   [&p, slotIndex] { return p.getNoise().getSlotActivity (slotIndex); },
                   [&p, slotIndex] { return p.getState().getRawParameterValue (Noise::slotIDs (slotIndex).on)->load() > 0.5f
                                         && p.getState().getRawParameterValue (IDs::bypass)->load() < 0.5f
                                         && ! p.getNoise().isMutedByTransport(); } }, accent),
      envFollow (p.getState(), Noise::slotIDs (slotIndex).envFollow, "ENV FOLLOW",
                 fr ("Le slot suit l'enveloppe (niveau et Env > Tone). Coupé : le slot reste constant."), accent),
      level   (p.getState(), Noise::slotIDs (slotIndex).level,   "Level",   fr ("Niveau du bruit de ce slot (-inf à 0 dB). Vers -40 dB : grain à peine perceptible."), accent),
      texture (p.getState(), Noise::slotIDs (slotIndex).texture, "Texture", fr ("Caractère propre au type : densité des crackles (Vinyl), brillance (Hiss), "
                                                                               "buzz (Hum), bande (Radio), finesse (Digital), brillance (White/Pink/Brown)."), accent),
      age     (p.getState(), Noise::slotIDs (slotIndex).age,     "Age",     fr ("Usure / saleté : disque plus abîmé, bande plus fatiguée, secteur plus sale, "
                                                                               "radio plus instable, glitches plus fréquents."), accent),
      hp      (p.getState(), Noise::slotIDs (slotIndex).hp,      "HP",      fr ("Passe-haut du bruit (20 Hz à 2 kHz) : retire le grave."), accent),
      lp      (p.getState(), Noise::slotIDs (slotIndex).lp,      "LP",      fr ("Passe-bas du bruit (1 à 20 kHz) : adoucit les aigus."), accent),
      width   (p.getState(), Noise::slotIDs (slotIndex).width,   "Width",   fr ("Largeur stéréo : 0 % = mono, 100 % = gauche et droite indépendants."), accent)
{
    for (auto* c : std::initializer_list<juce::Component*> { &on, &type, &icon, &envFollow, &level, &texture, &age, &hp, &lp, &width })
        addAndMakeVisible (c);
}

void CCBNoiseEditor::SlotCard::paint (juce::Graphics& g)
{
    ccb::CCBLookAndFeel::drawPanel (g, getLocalBounds().toFloat(), index == 0 ? "Slot A" : "Slot B", accent);
}

void CCBNoiseEditor::SlotCard::resized()
{
    auto a = getLocalBounds();
    on.setBounds (a.getRight() - 64, 5, 52, 22);

    a = a.withTrimmedTop (38).reduced (12, 4);
    auto top = a.removeFromTop (84);
    icon.setBounds (top.removeFromLeft (84));
    top.removeFromLeft (10);
    type.setBounds (top.removeFromTop (50));
    top.removeFromTop (6);
    envFollow.setBounds (top.removeFromTop (28));

    a.removeFromTop (8);
    const int rh = a.getHeight() / 2, w = a.getWidth() / 3;
    const int kh = juce::jmin (rh, w + 22);   // potard + libelle, sans grand vide entre les deux
    auto r1 = a.removeFromTop (rh).withSizeKeepingCentre (a.getWidth(), kh);
    auto r2 = a.withSizeKeepingCentre (a.getWidth(), kh);
    level.setBounds (r1.removeFromLeft (w).reduced (2, 2));
    texture.setBounds (r1.removeFromLeft (w).reduced (2, 2));
    age.setBounds (r1.reduced (2, 2));
    hp.setBounds (r2.removeFromLeft (w).reduced (2, 2));
    lp.setBounds (r2.removeFromLeft (w).reduced (2, 2));
    width.setBounds (r2.reduced (2, 2));
}

//==============================================================================
CCBNoiseEditor::Content::Content (CCBNoiseProcessor& p)
    : proc (p),
      scope ({ [&p] { return p.getNoise().getInputEnvelopeDb(); },
               [&p] { return p.getNoise().getNoiseLevelDb(); },
               [&p] { return p.getState().getRawParameterValue (IDs::bypass)->load() < 0.5f; },
               [&p]
               {
                   if (p.getState().getRawParameterValue (IDs::bypass)->load() > 0.5f) return juce::String ("BYPASS");
                   if (p.getNoise().isMutedByTransport()) return fr ("TRANSPORT À L'ARRÊT : BRUIT COUPÉ");
                   if (p.getState().getRawParameterValue (IDs::noiseOnly)->load() > 0.5f) return juce::String ("NOISE ONLY");
                   return juce::String();
               } },
             p.getState(), IDs::threshold, col::cyan, accent),
      slotA (p, 0),
      slotB (p, 1),
      detectSource (p.getState(), IDs::detectSource, "Detect", { "Sum", "Max" },
                    fr ("Détection sur la somme L+R (Sum) ou sur le plus fort des deux canaux (Max)."), accent),
      detectHpf   (p.getState(), IDs::detectHpf,   "Det. HPF",   fr ("Passe-haut de détection (20 Hz à 1 kHz) : évite que la basse pilote seule l'enveloppe."), accent),
      attack      (p.getState(), IDs::attack,      "Attack",     fr ("Vitesse à laquelle l'enveloppe monte (0.1 à 200 ms)."), accent),
      release     (p.getState(), IDs::release,     "Release",    fr ("Vitesse à laquelle l'enveloppe redescend (10 ms à 3 s)."), accent),
      sensitivity (p.getState(), IDs::sensitivity, "Sensitivity",fr ("Gain de détection : à monter si le synthé est faible."), accent, true),
      threshold   (p.getState(), IDs::threshold,   "Threshold",  fr ("Seuil : en dessous, le signal est considéré comme silencieux. "
                                                                    "Aussi déplaçable à la souris dans l'écran."), col::magenta),
      floor       (p.getState(), IDs::floor,       "Floor",      fr ("Niveau minimal du bruit modulé (relatif). -inf = il peut disparaître complètement."), accent),
      envAmount   (p.getState(), IDs::envAmount,   "Env Amount", fr ("+100 % : le bruit suit le synthé. 0 % : bruit constant. "
                                                                    "-100 % : le bruit remplit les silences et s'efface quand le synthé joue."), accent, true),
      envToTone   (p.getState(), IDs::envToTone,   "Env > Tone", fr ("L'enveloppe ouvre (+) ou ferme (-) le passe-bas des slots qui suivent l'enveloppe."), accent, true),
      mix         (p.getState(), IDs::mix,    "Mix",    fr ("Quantité de couche de bruit ajoutée. Le son d'origine garde son niveau."), col::cyan),
      dry         (p.getState(), IDs::dry,    "Dry",    fr ("Niveau du son d'origine. À baisser pour écouter le bruit seul."), col::cyan),
      output      (p.getState(), IDs::output, "Output", fr ("Volume de sortie (-24 à +12 dB)."), col::cyan),
      humFreq     (p.getState(), IDs::humFreq, "Hum", { "50 Hz", "60 Hz" },
                   fr ("Fréquence du secteur pour le type Hum : 50 Hz (Europe) ou 60 Hz (Amérique du Nord, Japon...)."), col::cyan),
      noiseOnly   (p.getState(), IDs::noiseOnly, "NOISE ONLY", fr ("Écoute le bruit seul (solo), pour le régler."), col::cyan),
      bypass      (p.getState(), IDs::bypass,    "BYPASS",     fr ("Contourne l'effet, sans clic."), col::magenta),
      stopWithTransport (p.getState(), IDs::stopWithTransport, "STOP W/ TRANSPORT",
                   fr ("Le bruit s'éteint en fondu quand Ableton est à l'arrêt, et revient à la lecture."), col::cyan),
      amount      (p.getState(), CCBNoiseProcessor::rndAmountID, "Amount",
                   fr ("Ampleur du RND : faible = petites variations, élevé = tirage complet (niveaux plus extrêmes possibles)."),
                   col::magenta, false, ccb::CCBKnob::Style::linear)
{
    for (auto* c : std::initializer_list<juce::Component*> { &scope, &slotA, &slotB, &detectSource, &detectHpf, &attack, &release,
                                                             &sensitivity, &threshold, &floor, &envAmount, &envToTone, &mix, &dry,
                                                             &output, &humFreq, &noiseOnly, &bypass, &stopWithTransport, &rnd, &amount })
        addAndMakeVisible (c);

    scope.setTooltip (fr ("Cyan : enveloppe du signal d'entrée. Vert : niveau du bruit résultant. "
                          "Ligne rose : seuil, à déplacer à la souris (double-clic = défaut)."));

    Noise::addRandomRanges (randomizer);
    rnd.setColour (juce::TextButton::buttonOnColourId, col::magenta);
    rnd.setTooltip (fr ("Tire de nouveaux réglages dans des plages musicales. Output, Dry, Bypass, Noise Only "
                        "et Stop w/ Transport ne bougent jamais."));
    rnd.onClick = [this]
    {
        const float a = proc.getState().getRawParameterValue (CCBNoiseProcessor::rndAmountID)->load() * 0.01f;
        randomizer.randomize (proc.getState(), a, rng);
    };
}

void CCBNoiseEditor::Content::paint (juce::Graphics& g)
{
    using L = ccb::CCBLookAndFeel;
    L::drawBackground (g, getLocalBounds().toFloat());

    // En-tete
    g.setFont (L::titleFont (30.0f));
    g.setColour (accent);
    g.drawText ("CCB", juce::Rectangle<float> (24.0f, 12.0f, 80.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::text);
    g.drawText ("// NOISE", juce::Rectangle<float> (92.0f, 12.0f, 200.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (L::monoFont (14.0f));
    g.drawText ("organic static unit", juce::Rectangle<float> (246.0f, 20.0f, 260.0f, 28.0f), juce::Justification::centredLeft);
    g.drawText ("v" JucePlugin_VersionString, juce::Rectangle<float> (W - 124.0f, 20.0f, 100.0f, 28.0f), juce::Justification::centredRight);

    L::drawPanel (g, followPanel, "Follower", accent);
    L::drawPanel (g, outPanel, "Sortie", col::cyan);

    g.setColour (col::dim);
    g.setFont (L::monoFont (13.0f));
    g.drawText (footer, juce::Rectangle<float> (24.0f, H - 24.0f, W - 48.0f, 20.0f), juce::Justification::centredLeft);
}

void CCBNoiseEditor::Content::resized()
{
    scope.setBounds (16, 60, (int) W - 32, 198);

    const float top = 270.0f, height = H - top - 30.0f, gap = 8.0f;
    const float avail = W - 32.0f - 3.0f * gap;
    const float slotW = avail * 0.252f, followW = avail * 0.278f, outW = avail - 2.0f * slotW - followW;
    float x = 16.0f;
    slotA.setBounds (juce::Rectangle<float> (x, top, slotW, height).toNearestInt());   x += slotW + gap;
    slotB.setBounds (juce::Rectangle<float> (x, top, slotW, height).toNearestInt());   x += slotW + gap;
    followPanel = { x, top, followW, height };                                         x += followW + gap;
    outPanel = { x, top, outW, height };

    auto inner = [] (juce::Rectangle<float> r) { return r.withTrimmedTop (36.0f).reduced (12.0f, 4.0f).toNearestInt(); };

    // Follower : source de detection, puis grille 3 x 3
    {
        auto a = inner (followPanel);
        detectSource.setBounds (a.removeFromTop (50));
        a.removeFromTop (8);
        const int rh = a.getHeight() / 3, w = a.getWidth() / 3;
        const int kh = juce::jmin (rh, w + 20);
        auto r1 = a.removeFromTop (rh).withSizeKeepingCentre (a.getWidth(), kh);
        auto r2 = a.removeFromTop (rh).withSizeKeepingCentre (a.getWidth(), kh);
        auto r3 = a.withSizeKeepingCentre (a.getWidth(), kh);
        detectHpf.setBounds (r1.removeFromLeft (w).reduced (2, 3));
        attack.setBounds (r1.removeFromLeft (w).reduced (2, 3));
        release.setBounds (r1.reduced (2, 3));
        sensitivity.setBounds (r2.removeFromLeft (w).reduced (2, 3));
        threshold.setBounds (r2.removeFromLeft (w).reduced (2, 3));
        floor.setBounds (r2.reduced (2, 3));
        const int w2 = r3.getWidth() / 2;
        envAmount.setBounds (r3.removeFromLeft (w2).reduced (6, 2));
        envToTone.setBounds (r3.reduced (6, 2));
    }

    // Sortie
    {
        auto a = inner (outPanel);
        auto row = a.removeFromTop (100);
        const int w = row.getWidth() / 3;
        mix.setBounds (row.removeFromLeft (w).reduced (1, 0));
        dry.setBounds (row.removeFromLeft (w).reduced (1, 0));
        output.setBounds (row.reduced (1, 0));
        a.removeFromTop (8);
        humFreq.setBounds (a.removeFromTop (50));
        a.removeFromTop (12);
        auto t1 = a.removeFromTop (30);
        noiseOnly.setBounds (t1.removeFromLeft (t1.getWidth() / 2).reduced (2, 0));
        bypass.setBounds (t1.reduced (2, 0));
        a.removeFromTop (8);
        stopWithTransport.setBounds (a.removeFromTop (30).reduced (2, 0));
        a.removeFromTop (14);
        auto r3 = a.removeFromTop (44);
        rnd.setBounds (r3.removeFromLeft (70).withTrimmedTop (8).reduced (2, 0));
        r3.removeFromLeft (12);
        amount.setBounds (r3);
    }
}

//==============================================================================
CCBNoiseEditor::CCBNoiseEditor (CCBNoiseProcessor& p)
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

CCBNoiseEditor::~CCBNoiseEditor()
{
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void CCBNoiseEditor::resized()
{
    const float scale = (float) getWidth() / W;
    content.setTransform (juce::AffineTransform::scale (scale));
    if (! ready)
        return;
    proc.uiWidth  = getWidth();
    proc.uiHeight = getHeight();
}

void CCBNoiseEditor::timerCallback()
{
    const double sr = proc.getSampleRate();
    juce::String f = fr ("latence 0 éch.");
    if (sr > 0.0)
        f << "  //  " << juce::String (sr / 1000.0, 1) << " kHz";
    const auto t = proc.getLastTransport();
    f << fr ("  //  transport : ") << (t == Noise::Transport::playing ? fr ("lecture")
                                     : t == Noise::Transport::stopped ? fr ("arrêt") : fr ("inconnu"));
    f << fr ("  //  double-clic = valeur par défaut");
    if (f != content.footer)
    {
        content.footer = f;
        content.repaint (0, (int) H - 30, (int) W, 30);
    }
}
