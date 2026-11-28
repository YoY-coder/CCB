#include "NoisePanel.h"
#include "ui/CCBGlyphs.h"

namespace ccb
{

namespace
{
    using Noise = NoiseProcessor;
    using IDs = Noise::IDs;
    juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

    std::vector<IconSpec> typeIconSpecs()
    {
        const char* shortNames[] = { "Vinyl", "Tape", "Cass.", "Hum", "Radio", "Digi", "White", "Pink", "Brown" };
        const char* tips[] = { "Vinyl : crackle, pops, souffle de surface, rumble",
                               "Tape Hiss : souffle de bande (bosse 3-8 kHz)",
                               "Cassette : souffle sombre + bruit mécanique",
                               "Hum : ronflement secteur et buzz",
                               "Radio : statique AM / ondes courtes",
                               "Digital : vieux convertisseur, glitches",
                               "White : bruit blanc", "Pink : bruit rose", "Brown : bruit brun" };
        std::vector<IconSpec> v;
        for (int t = 0; t < Noise::numTypes; ++t)
            v.push_back ({ shortNames[t], glyphs::noiseType (t), juce::String::fromUTF8 (tips[t]) });
        return v;
    }
}

//==============================================================================
NoiseSlotDetail::NoiseSlotDetail (juce::AudioProcessorValueTreeState& s, int sl, juce::Colour a)
    : slot (sl),
      texture (s, Noise::slotIDs (sl).texture, "Texture",
               fr ("Caractère propre au type : densité des crackles (Vinyl), brillance (Hiss), "
                   "buzz (Hum), bande (Radio), finesse (Digital), brillance (White/Pink/Brown)."), a),
      age     (s, Noise::slotIDs (sl).age,   "Age",   fr ("Usure / saleté : disque plus abîmé, bande plus fatiguée, secteur plus sale..."), a),
      hp      (s, Noise::slotIDs (sl).hp,    "HP",    fr ("Passe-haut du bruit (20 Hz à 2 kHz) : retire le grave."), a),
      lp      (s, Noise::slotIDs (sl).lp,    "LP",    fr ("Passe-bas du bruit (1 à 20 kHz) : adoucit les aigus."), a),
      width   (s, Noise::slotIDs (sl).width, "Width", fr ("Largeur stéréo : 0 % = mono, 100 % = gauche et droite indépendants."), a),
      envFollow (s, Noise::slotIDs (sl).envFollow, "ENV FOLLOW",
                 fr ("Le slot suit l'enveloppe (niveau et Env > Tone). Coupé : le slot reste constant."), a),
      accent (a)
{
    for (auto* c : std::initializer_list<juce::Component*> { &texture, &age, &hp, &lp, &width, &envFollow, &close })
        addAndMakeVisible (c);
    close.setButtonText (fr ("×"));
    close.setTooltip (fr ("Fermer"));
    getProperties().set ("ccbOverlay", true);
    getProperties().set ("ccbPopup", true);
}

void NoiseSlotDetail::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (r.translated (0.0f, 4.0f), 6.0f);
    g.setColour (colours::panel.withAlpha (0.98f));
    g.fillRoundedRectangle (r, 6.0f);
    juce::Path frame;
    frame.addRoundedRectangle (r.reduced (0.5f), 6.0f);
    CCBLookAndFeel::strokeGlow (g, frame, accent.withAlpha (0.7f), 1.2f, 0.8f);
    g.setColour (accent);
    g.fillRect (14.0f, 13.0f, 3.0f, 8.0f);
    g.setColour (colours::text);
    g.setFont (CCBLookAndFeel::titleFont (14.0f));
    g.drawText (fr (slot == 0 ? "SLOT A — RÉGLAGES DÉTAILLÉS" : "SLOT B — RÉGLAGES DÉTAILLÉS"),
                juce::Rectangle<float> (24.0f, 4.0f, 400.0f, 26.0f), juce::Justification::centredLeft);
}

void NoiseSlotDetail::resized()
{
    auto r = getLocalBounds().reduced (12, 6);
    auto head = r.removeFromTop (28);
    close.setBounds (head.removeFromRight (30).reduced (0, 2));
    head.removeFromRight (8);
    envFollow.setBounds (head.removeFromRight (130).reduced (0, 2));
    r.removeFromTop (6);
    const int w = r.getWidth() / 5;
    for (auto* k : { &texture, &age, &hp, &lp, &width })
        k->setBounds (r.removeFromLeft (w).reduced (3, 0));
}

//==============================================================================
NoiseSlotCard::NoiseSlotCard (juce::AudioProcessorValueTreeState& s, const NoiseProcessor& n, int sl, juce::Colour a)
    : slot (sl),
      typeIcons (s, Noise::slotIDs (sl).type, typeIconSpecs(), a),
      icon ({ [&s, sl] { return (int) s.getRawParameterValue (Noise::slotIDs (sl).type)->load(); },
              [&n, sl] { return n.getSlotActivity (sl); },
              [&s, &n, sl] { return s.getRawParameterValue (Noise::slotIDs (sl).on)->load() > 0.5f
                                 && s.getRawParameterValue (IDs::bypass)->load() < 0.5f
                                 && ! n.isMutedByTransport(); } }, a),
      levelReadout (s, Noise::slotIDs (sl).level, "Level", a, 30.0f, juce::Justification::right),
      state (s), noise (n), accent (a),
      pOn (s.getParameter (Noise::slotIDs (sl).on)), pLevel (s.getParameter (Noise::slotIDs (sl).level)),
      pType (s.getParameter (Noise::slotIDs (sl).type)), pEnvFollow (s.getRawParameterValue (Noise::slotIDs (sl).envFollow))
{
    registerParam (*this, Noise::slotIDs (sl).on);
    registerParam (*this, Noise::slotIDs (sl).level);
    typeIcons.setCellWidth (44);
    addAndMakeVisible (typeIcons);
    addAndMakeVisible (icon);
    addAndMakeVisible (levelReadout);
    setTooltip (fr ("Glisser ↕ : niveau.  Clic : réglages détaillés.  Clic droit : active / coupe.  "
                    "Clic sur la grande icône : type suivant."));
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    getProperties().set ("ccbDraggable", true);   // tests : glisser verticalement regle le niveau
    startTimerHz (30);
}

NoiseSlotCard::~NoiseSlotCard() { stopTimer(); }

bool NoiseSlotCard::isOn() const { return pOn->getValue() > 0.5f; }

void NoiseSlotCard::timerCallback()
{
    const float a = noise.getSlotActivity (slot);
    activity = a > activity ? a : activity * 0.9f;
    levelReadout.setAlpha (isOn() ? 1.0f : 0.45f);
    repaint();
}

void NoiseSlotCard::resized()
{
    auto r = getLocalBounds().reduced (12, 8);
    auto top = r.removeFromTop (26);
    juce::ignoreUnused (top);
    typeIcons.setBounds (r.removeFromBottom (CCBModeIcons::cellHeight));
    r.removeFromBottom (6);
    icon.setBounds (r.removeFromLeft (r.getHeight()).reduced (2));
    r.removeFromLeft (12);
    levelReadout.setBounds (r.removeFromRight (170).withSizeKeepingCentre (170, 56));
}

void NoiseSlotCard::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const bool on = isOn();
    g.setColour (colours::panel.withAlpha (on ? 0.85f : 0.55f));
    g.fillRoundedRectangle (r, 6.0f);
    juce::Path frame;
    frame.addRoundedRectangle (r.reduced (0.5f), 6.0f);
    if (on) CCBLookAndFeel::strokeGlow (g, frame, accent.withAlpha (0.6f), 1.0f, 0.5f);
    else    { g.setColour (colours::line); g.strokePath (frame, juce::PathStrokeType (1.0f)); }

    // Titre et etat
    auto head = r.reduced (12.0f, 8.0f).removeFromTop (22.0f);
    g.setFont (CCBLookAndFeel::titleFont (14.0f));
    g.setColour (on ? colours::text : colours::dim);
    g.drawText (slot == 0 ? "SLOT A" : "SLOT B", head, juce::Justification::centredLeft);
    g.setFont (CCBLookAndFeel::monoFont (13.0f));
    g.setColour (on ? accent : colours::magenta.withAlpha (0.8f));
    const auto typeName = juce::String (noise::noiseTypeNames()[juce::jlimit (0, Noise::numTypes - 1, juce::roundToInt (pType->convertFrom0to1 (pType->getValue())))]);
    g.drawText ((on ? juce::String ("ON  ") : juce::String ("OFF  ")) + typeName.toUpperCase()
                    + (pEnvFollow->load() > 0.5f ? "  //  ENV" : ""),
                head.withTrimmedLeft (70.0f), juce::Justification::centredLeft);

    // Barre d'activite (le bruit qui joue) a cote de la valeur
    const auto lr = levelReadout.getBounds().toFloat();
    auto bar = juce::Rectangle<float> (lr.getX() - 150.0f, lr.getCentreY() + 6.0f, 140.0f, 4.0f);
    g.setColour (colours::line);
    g.fillRoundedRectangle (bar, 2.0f);
    g.setColour (accent.withAlpha (on ? 0.9f : 0.3f));
    g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, activity)), 2.0f);
    g.setColour (colours::dim);
    g.setFont (CCBLookAndFeel::titleFont (11.0f));
    g.drawText (fr ("ACTIVITÉ"), bar.translated (0.0f, -18.0f).withHeight (14.0f), juce::Justification::centredLeft);
}

void NoiseSlotCard::mouseDown (const juce::MouseEvent& e)
{
    dragged = false;
    if (e.mods.isPopupMenu())
    {
        pOn->beginChangeGesture();
        pOn->setValueNotifyingHost (isOn() ? 0.0f : 1.0f);
        pOn->endChangeGesture();
        return;
    }
    lastPos = e.position;
    accum = 0.0f;
    levelStart = pLevel->getValue();
    pLevel->beginChangeGesture();
}

void NoiseSlotCard::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    const auto d = e.position - lastPos;
    lastPos = e.position;
    accum -= d.y * (e.mods.isShiftDown() ? 0.125f : 1.0f);
    if (std::abs (accum) > 2.0f || dragged)
    {
        dragged = true;
        pLevel->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, levelStart + accum / 220.0f));
    }
}

void NoiseSlotCard::mouseUp (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    pLevel->endChangeGesture();
    if (dragged || e.getNumberOfClicks() > 1) return;
    if (icon.getBounds().contains (e.getPosition()))
    {
        // Clic sur la grande icone : type suivant (Shift : precedent)
        const int n = Noise::numTypes;
        const int cur = juce::roundToInt (pType->convertFrom0to1 (pType->getValue()));
        const int next = (cur + (e.mods.isShiftDown() ? n - 1 : 1)) % n;
        pType->beginChangeGesture();
        pType->setValueNotifyingHost (pType->convertTo0to1 ((float) next));
        pType->endChangeGesture();
        return;
    }
    if (onOpenDetail) onOpenDetail (slot);
}

void NoiseSlotCard::mouseDoubleClick (const juce::MouseEvent&)
{
    pLevel->beginChangeGesture();
    pLevel->setValueNotifyingHost (pLevel->getDefaultValue());
    pLevel->endChangeGesture();
}

//==============================================================================
NoiseScreen::NoiseScreen (juce::AudioProcessorValueTreeState& s, const NoiseProcessor& n, juce::Colour a)
    : CCBInteractiveScreen (s, a, 30),
      scope ({ [&n] { return n.getInputEnvelopeDb(); },
               [&n] { return n.getNoiseLevelDb(); },
               [&s] { return s.getRawParameterValue (IDs::bypass)->load() < 0.5f; },
               [&s, &n]
               {
                   if (s.getRawParameterValue (IDs::bypass)->load() > 0.5f) return juce::String ("BYPASS");
                   if (n.isMutedByTransport()) return fr ("TRANSPORT À L'ARRÊT : BRUIT COUPÉ");
                   if (s.getRawParameterValue (IDs::noiseOnly)->load() > 0.5f) return juce::String ("NOISE ONLY");
                   return juce::String();
               } },
             s, IDs::threshold, colours::cyan, a),
      cardA (s, n, 0, a), cardB (s, n, 1, a),
      detailA (s, 0, a), detailB (s, 1, a)
{
    scope.setTooltip (fr ("Cyan : enveloppe du signal d'entrée. Vert : niveau du bruit résultant. "
                          "Ligne rose : seuil (Threshold), à déplacer à la souris (double-clic = défaut)."));
    scope.getProperties().set ("ccbDraggable", true);   // tests : la ligne de seuil se deplace a la souris
    addAndMakeVisible (scope);
    addAndMakeVisible (cardA);
    addAndMakeVisible (cardB);
    addChildComponent (detailA);
    addChildComponent (detailB);
    cardA.onOpenDetail = cardB.onOpenDetail = [this] (int sl) { openDetail (sl); };
    detailA.close.onClick = detailB.close.onClick = [this] { closeDetail(); };
}

void NoiseScreen::resized()
{
    auto r = getLocalBounds().reduced (10);
    scope.setBounds (r.removeFromTop (juce::roundToInt ((float) r.getHeight() * 0.5f)));
    r.removeFromTop (10);
    const int w = (r.getWidth() - 10) / 2;
    cardA.setBounds (r.removeFromLeft (w));
    r.removeFromLeft (10);
    cardB.setBounds (r);
    // Panneau flottant : au-dessus de l'oscilloscope, aligne sur la carte
    for (auto* d : { &detailA, &detailB })
    {
        const auto& card = d->slot == 0 ? cardA : cardB;
        d->setBounds (juce::Rectangle<int> (card.getX() + 10, scope.getY() + 24, juce::jmin (card.getWidth() - 20, 470), 150));
    }
}

void NoiseScreen::openDetail (int slot)
{
    auto& show = slot == 0 ? detailA : detailB;
    auto& hide = slot == 0 ? detailB : detailA;
    hide.setVisible (false);
    show.setVisible (! show.isVisible());
    show.toFront (false);
}

void NoiseScreen::closeDetail()
{
    detailA.setVisible (false);
    detailB.setVisible (false);
}

//==============================================================================
NoisePanel::NoisePanel (juce::AudioProcessorValueTreeState& s, const NoiseProcessor& n, const juce::String& amountID)
    : CCBModuleLayout (s, "Noise", "organic static unit", colours::phosphor, amountID),
      screen (s, n, colours::phosphor),
      envAmount (s, IDs::envAmount, "Env Amount",
                 fr ("+100 % : le bruit suit le synthé. 0 % : bruit constant. "
                     "-100 % : le bruit remplit les silences et s'efface quand le synthé joue."), colours::phosphor, true),
      attack  (s, IDs::attack,  "Attack",  fr ("Vitesse à laquelle l'enveloppe monte (0.1 à 200 ms)."), colours::phosphor),
      release (s, IDs::release, "Release", fr ("Temps que met le bruit à retomber (ou à revenir) après une note (10 ms à 3 s)."), colours::phosphor),
      floor   (s, IDs::floor,   "Floor",   fr ("Niveau minimal du bruit modulé (relatif). -inf = il peut disparaître complètement."), colours::phosphor),
      mix     (s, IDs::mix,     "Mix",     fr ("Quantité de couche de bruit ajoutée. Le son d'origine garde son niveau."), colours::phosphor),
      detectSource (s, IDs::detectSource, "Detect", { "Sum", "Max" },
                    fr ("Détection sur la somme L+R (Sum) ou sur le plus fort des deux canaux (Max)."), colours::phosphor),
      humFreq (s, IDs::humFreq, "Hum", { "50 Hz", "60 Hz" },
               fr ("Fréquence du secteur pour le type Hum : 50 Hz (Europe) ou 60 Hz (Amérique du Nord, Japon...)."), colours::phosphor),
      detectHpf   (s, IDs::detectHpf,   "Det. HPF",    fr ("Passe-haut de détection (20 Hz à 1 kHz) : évite que la basse pilote seule l'enveloppe."), colours::phosphor),
      sensitivity (s, IDs::sensitivity, "Sensitivity", fr ("Gain de détection : à monter si le synthé est faible."), colours::phosphor, true),
      envToTone   (s, IDs::envToTone,   "Env > Tone",  fr ("L'enveloppe ouvre (+) ou ferme (-) le passe-bas des slots qui suivent l'enveloppe."), colours::phosphor, true),
      dry         (s, IDs::dry,         "Dry",         fr ("Niveau du son d'origine. À baisser pour écouter le bruit seul."), colours::phosphor),
      noiseOnly   (s, IDs::noiseOnly, "NOISE ONLY", fr ("Écoute le bruit seul (solo), pour le régler."), colours::phosphor),
      stopWithTransport (s, IDs::stopWithTransport, "STOP W/ TRANSPORT",
                         fr ("Le bruit s'éteint en fondu quand Ableton est à l'arrêt, et revient à la lecture."), colours::phosphor)
{
    Noise::addRandomRanges (getRandomizer());
    setScreen (screen);

    envAmount.setHighlighted (true);
    knobRow.add (envAmount, 1.3f);
    for (auto* k : { &attack, &release, &floor, &mix })
        knobRow.add (*k);

    drawer.addPair (detectSource, humFreq, 50);
    drawer.addKnob (detectHpf);
    drawer.addKnob (sensitivity);
    drawer.addKnob (envToTone);
    drawer.addKnob (dry);
    drawer.addWide (noiseOnly, 30);
    drawer.addWide (stopWithTransport, 30);
    setStandardDrawerFooter (IDs::output, IDs::bypass);

    footerText = [] { return fr ("latence 0 éch."); };
}

} // namespace ccb
