#include "CompPanel.h"
#include "ui/CCBGlyphs.h"

namespace ccb
{

namespace
{
    using IDs = CompProcessor::IDs;
    juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
}

//==============================================================================
CompScreen::CompScreen (juce::AudioProcessorValueTreeState& s, const CompProcessor& c, const juce::String& meterSourceID,
                        juce::Colour a)
    : CCBInteractiveScreen (s, a, 30),
      vu ({ [&c] { return c.getGainReductionDb(); },
            [&c] { return c.getInputLevelDb(); },
            [&c] { return c.getOutputLevelDb(); },
            [&s, meterSourceID] { return (int) s.getRawParameterValue (meterSourceID)->load(); },
            [&s] { return s.getRawParameterValue (IDs::bypass)->load() < 0.5f; } }, a),
      meterSource (s, meterSourceID, fr ("Vu-mètre"), { "GR", "IN", "OUT" },
                   fr ("Ce que montre l'aiguille : réduction de gain, niveau d'entrée ou de sortie."), a),
      comp (c),
      pMode (s.getRawParameterValue (IDs::mode)), pThr (s.getRawParameterValue (IDs::threshold)),
      pRatio (s.getRawParameterValue (IDs::ratio)), pKnee (s.getRawParameterValue (IDs::knee)),
      pAbm (s.getRawParameterValue (IDs::allButtons)), pBypass (s.getRawParameterValue (IDs::bypass))
{
    registerParam (*this, IDs::threshold);
    registerParam (*this, IDs::ratio);
    addAndMakeVisible (vu);
    addAndMakeVisible (meterSource);
    setTooltip (fr ("Glisser le point de seuil ↔ : Threshold.  Glisser au-dessus du seuil ↕ : Ratio.  "
                    "Shift = fin, double-clic = défaut."));
}

void CompScreen::resized()
{
    auto r = getLocalBounds().reduced (14);
    auto left = r.removeFromLeft (juce::roundToInt ((float) r.getWidth() * 0.42f));
    // Le vu-metre est dessine pour un ratio large (comme dans l'ancienne interface : 468 x 262)
    const int vuH = juce::roundToInt ((float) left.getWidth() * 262.0f / 468.0f);
    const int total = vuH + 12 + 52;
    auto block = left.withSizeKeepingCentre (left.getWidth(), juce::jmin (left.getHeight(), total));
    vu.setBounds (block.removeFromTop (vuH));
    block.removeFromTop (12);
    meterSource.setBounds (block.removeFromTop (52).reduced (40, 0));
}

juce::Rectangle<float> CompScreen::curveArea() const
{
    auto r = getLocalBounds().toFloat().reduced (14.0f);
    r.removeFromLeft (r.getWidth() * 0.42f + 24.0f);
    r.removeFromTop (70.0f);       // place pour les valeurs neon
    r.removeFromBottom (30.0f);    // place pour l'aide au survol
    const float s = juce::jmin (r.getWidth(), r.getHeight());
    return r.withSizeKeepingCentre (s, s);
}

juce::Point<float> CompScreen::toScreen (float inDb, float outDb) const
{
    const auto a = curveArea();
    return { a.getX() + (inDb - minDb) / -minDb * a.getWidth(),
             a.getBottom() - (juce::jlimit (minDb, 0.0f, outDb) - minDb) / -minDb * a.getHeight() };
}

float CompScreen::xToDb (float x) const
{
    const auto a = curveArea();
    return minDb + (x - a.getX()) / a.getWidth() * -minDb;
}

/** Courbe statique affichee (approximation fidele de chaque modele). */
float CompScreen::staticOut (float inDb) const
{
    const int mode = (int) pMode->load();
    const float thr = pThr->load();
    float ratio = pRatio->load(), knee = pKnee->load();
    if (mode == 0)      { ratio = comp::optoRatio (ratio); knee = 12.0f; }
    else if (mode == 2) { ratio = pAbm->load() > 0.5f ? 40.0f : comp::fetRatioStep (ratio); knee = pAbm->load() > 0.5f ? 8.0f : 3.0f; }
    const float slope = 1.0f - 1.0f / juce::jmax (1.0f, ratio);
    return inDb - comp::kneeCurve (inDb - thr, slope, knee);
}

void CompScreen::tick (float)
{
    grHistory[historyWrite] = juce::jmax (0.0f, comp.getGainReductionDb());
    historyWrite = (historyWrite + 1) % historySize;
    const float in = comp.getInputLevelDb();
    levelDb = in > levelDb ? in : levelDb + 0.25f * (in - levelDb);
}

void CompScreen::paintContent (juce::Graphics& g)
{
    const auto a = curveArea();

    // Historique de reduction de gain : defile de droite a gauche, depuis le haut
    {
        juce::Path h;
        h.startNewSubPath (a.getX(), a.getY());
        for (int k = 0; k < historySize; ++k)
        {
            const float gr = grHistory[(historyWrite + k) % historySize];
            h.lineTo (a.getX() + a.getWidth() * (float) k / (float) (historySize - 1),
                      a.getY() + juce::jmin (1.0f, gr / 24.0f) * a.getHeight() * 0.6f);
        }
        h.lineTo (a.getRight(), a.getY());
        h.closeSubPath();
        g.setColour (colours::magenta.withAlpha (0.10f));
        g.fillPath (h);
        g.setColour (colours::magenta.withAlpha (0.35f));
        g.strokePath (h, juce::PathStrokeType (1.0f));
    }

    // Grille
    g.setFont (CCBLookAndFeel::monoFont (11.0f));
    for (float db = minDb; db <= 0.0f; db += 12.0f)
    {
        g.setColour (accent.withAlpha (db > -0.1f || db < minDb + 0.1f ? 0.18f : 0.07f));
        g.drawLine ({ toScreen (db, minDb), toScreen (db, 0.0f) }, 1.0f);
        g.drawLine ({ toScreen (minDb, db), toScreen (0.0f, db) }, 1.0f);
        g.setColour (colours::dim.withAlpha (0.7f));
        g.drawText (juce::String ((int) db), juce::Rectangle<float> (a.getX() - 30.0f, toScreen (minDb, db).y - 7.0f, 26.0f, 14.0f),
                    juce::Justification::centredRight);
    }
    {
        juce::Path diag, dashed;
        diag.startNewSubPath (toScreen (minDb, minDb));
        diag.lineTo (toScreen (0.0f, 0.0f));
        const float dashes[] = { 3.0f, 5.0f };
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, diag, dashes, 2);
        g.setColour (colours::dim.withAlpha (0.35f));
        g.fillPath (dashed);
    }

    // Courbe
    juce::Path curve;
    for (int i = 0; i <= 120; ++i)
    {
        const float in = minDb + -minDb * (float) i / 120.0f;
        const auto p = toScreen (in, staticOut (in));
        if (i == 0) curve.startNewSubPath (p); else curve.lineTo (p);
    }
    const bool lit = pBypass->load() < 0.5f;
    CCBLookAndFeel::strokeGlow (g, curve, lit ? accent : colours::dim, 2.2f, lit ? 1.4f : 0.3f);

    // Zone "au-dessus du seuil" (prise pour le ratio) quand on la survole / tire
    const float thr = pThr->load();
    const auto tp = toScreen (thr, staticOut (thr));
    if (grab == Grab::ratio)
    {
        g.setColour (accent.withAlpha (0.06f));
        g.fillRect (juce::Rectangle<float> (tp.x, a.getY(), a.getRight() - tp.x, a.getHeight()));
    }

    // Point de seuil (poignee)
    g.setColour (colours::magenta.withAlpha (0.25f));
    g.fillEllipse (juce::Rectangle<float> (22.0f, 22.0f).withCentre (tp));
    g.setColour (colours::magenta);
    g.drawEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (tp), grab == Grab::threshold ? 2.5f : 1.6f);
    g.drawLine (tp.x, a.getBottom(), tp.x, a.getBottom() - 6.0f, 1.0f);

    // Niveau courant sur la courbe
    if (levelDb > minDb)
    {
        const auto lp = toScreen (levelDb, staticOut (levelDb) - 0.0f);
        g.setColour (accent.withAlpha (0.3f));
        g.fillEllipse (juce::Rectangle<float> (18.0f, 18.0f).withCentre (lp));
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (lp));
    }

    g.setFont (CCBLookAndFeel::monoFont (12.0f));
    g.setColour (colours::dim.withAlpha (0.8f));
    g.drawText (fr ("ENTRÉE → SORTIE (dB)"), a.withTrimmedTop (a.getHeight()).withHeight (16.0f).translated (0.0f, 2.0f),
                juce::Justification::centredRight, false);
}

bool CompScreen::controlMouseDown (const juce::MouseEvent& e)
{
    const auto a = curveArea().expanded (8.0f);
    if (! a.contains (e.position) || e.mods.isPopupMenu()) return false;
    const float thr = pThr->load();
    const auto tp = toScreen (thr, staticOut (thr));
    grabAccum = 0.0f;
    if (e.position.getDistanceFrom (tp) < 16.0f || e.position.x < tp.x)
    {
        grab = Grab::threshold;
        grabStart = state.getParameter (IDs::threshold)->getValue();
        beginGesture (IDs::threshold);
    }
    else
    {
        grab = Grab::ratio;
        grabStart = state.getParameter (IDs::ratio)->getValue();
        beginGesture (IDs::ratio);
    }
    return true;
}

void CompScreen::controlMouseDrag (const juce::MouseEvent& e)
{
    const auto d = fineDelta (e);
    if (grab == Grab::threshold)
    {
        grabAccum += d.x;
        // 1 pixel = 1 / largeur de la plage (-60..0 dB) : le point suit la souris
        setNormalised (IDs::threshold, grabStart + grabAccum / curveArea().getWidth());
    }
    else if (grab == Grab::ratio)
    {
        grabAccum -= d.y;
        auto* p = state.getParameter (IDs::ratio);
        const float v = juce::jlimit (0.0f, 1.0f, grabStart + grabAccum / 260.0f);
        if ((int) pMode->load() == 2)
            // FET : crans 4 / 8 / 12 / 20, comme les boutons d'un 1176
            p->setValueNotifyingHost (p->convertTo0to1 (comp::fetRatioStep (p->convertFrom0to1 (v))));
        else
            p->setValueNotifyingHost (v);
    }
}

void CompScreen::controlMouseUp (const juce::MouseEvent&)
{
    if (grab == Grab::threshold) endGesture (IDs::threshold);
    if (grab == Grab::ratio)     endGesture (IDs::ratio);
    grab = Grab::none;
}

bool CompScreen::controlDoubleClick (const juce::MouseEvent& e)
{
    if (! curveArea().expanded (8.0f).contains (e.position)) return false;
    const float thr = pThr->load();
    const auto tp = toScreen (thr, staticOut (thr));
    const char* id = (e.position.getDistanceFrom (tp) < 16.0f || e.position.x < tp.x) ? IDs::threshold : IDs::ratio;
    auto* p = state.getParameter (id);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->getDefaultValue());
    p->endChangeGesture();
    return true;
}

juce::String CompScreen::hintText() const
{
    return fr ("↔ POINT : THRESHOLD ") + valueText (IDs::threshold) + fr ("    ↕ AU-DESSUS : RATIO ") + valueText (IDs::ratio)
         + "    SHIFT = FIN";
}

//==============================================================================
CompPanel::CompPanel (juce::AudioProcessorValueTreeState& s, const CompProcessor& c, const juce::String& amountID,
                      const juce::String& meterSourceID)
    : CCBModuleLayout (s, "Comp", "dynamic memory unit", colours::amber, amountID),
      screen (s, c, meterSourceID, colours::amber),
      modeIcons (s, IDs::mode, { { "Opto", glyphs::compOpto(), fr ("lent et doux, cellule optique : idéal pour lisser") },
                                 { "VCA",  glyphs::compVca(),  fr ("précis et propre, tous les réglages disponibles") },
                                 { "FET",  glyphs::compFet(),  fr ("rapide et nerveux, ratios crantés 4 / 8 / 12 / 20") } }, colours::amber),
      allButtonsIcon (s, IDs::allButtons, { { "All Btn", glyphs::allButtons(),
                                              fr ("« tous les boutons enfoncés » : ratio extrême, distorsion et pompage agressifs") } },
                      colours::magenta),
      thresholdReadout (s, IDs::threshold, "Threshold", colours::amber, 30.0f),
      ratioReadout (s, IDs::ratio, "Ratio", colours::amber, 30.0f),
      attack  (s, IDs::attack,  "Attack",
               fr ("Vitesse de réaction. VCA : 0.1 à 100 ms. FET : 20 µs à 1 ms (courbe 1176). "
                   "Opto : échelle autour de ~10 ms, plus lent <-> plus rapide."), colours::amber),
      release (s, IDs::release, "Release",
               fr ("Vitesse de relâchement. VCA : 10 ms à 2 s. FET : 50 ms à 1.1 s. "
                   "Opto : 1re phase affichée (~60 ms), puis phase lente de 0.5 à 5 s selon l'historique."), colours::amber),
      color   (s, IDs::color,   "Color",  fr ("Dose la saturation propre au modèle. 0 = quasi propre, 100 % = bien coloré."), colours::amber),
      makeup  (s, IDs::makeup,  "Makeup", fr ("Gain de compensation manuel (0 à +24 dB)."), colours::amber),
      mix     (s, IDs::mix,     "Mix",    fr ("Compression parallèle : dosage entre le son d'origine et le son compressé."), colours::amber),
      knee    (s, IDs::knee,    "Knee",   fr ("Douceur de l'entrée en compression (VCA). Fixe en Opto et FET."), colours::amber),
      detect  (s, IDs::detect,  "Detect", fr ("Détection Peak (nerveuse) <-> RMS (plus musicale). VCA uniquement."), colours::amber),
      scHpf   (s, IDs::scHpf,   "SC HPF", fr ("Filtre passe-haut sur la détection : le grave ne fait plus tout pomper."), colours::amber),
      stereoLink (s, IDs::stereoLink, "Link", fr ("0 % : gauche et droite compressés séparément. 100 % : détection liée, image stable."), colours::amber),
      autoRelease (s, IDs::autoRelease, "AUTO REL",
                   fr ("Release automatique dépendant du programme : rapide sur les transitoires, lent sur les sons tenus (VCA)."), colours::amber),
      autoMakeup (s, IDs::autoMakeup, "AUTO MAKEUP",
                  fr ("Compensation automatique estimée d'après Threshold et Ratio. S'ajoute au Makeup."), colours::amber)
{
    CompProcessor::addRandomRanges (getRandomizer());

    setScreen (screen);
    addHeaderItem (modeIcons, modeIcons.getPreferredWidth());
    addHeaderItem (allButtonsIcon, allButtonsIcon.getPreferredWidth());

    // Valeurs neon au-dessus de la courbe (cote droit de l'ecran)
    const auto ca = screen.curveArea().toNearestInt();
    addScreenOverlay (thresholdReadout, { ca.getX() - 20, 12, 190, 52 });
    addScreenOverlay (ratioReadout, { ca.getX() + 190, 12, 150, 52 });

    for (auto* k : { &attack, &release, &color, &makeup, &mix })
        knobRow.add (*k);

    drawer.addSection (fr ("Détection"));
    drawer.addKnob (knee);
    drawer.addKnob (detect);
    drawer.addKnob (scHpf);
    drawer.addKnob (stereoLink);
    drawer.addSection ("Automatismes");
    drawer.addPair (autoRelease, autoMakeup, 30);
    setStandardDrawerFooter (IDs::output, IDs::bypass);

    footerText = [&c] { return fr ("latence ") + juce::String (c.getLatencySamples()) + fr (" éch."); };

    modeAtt = std::make_unique<juce::ParameterAttachment> (*s.getParameter (IDs::mode),
                                                           [this] (float v) { updateForMode (juce::roundToInt (v)); });
    modeAtt->sendInitialUpdate();
}

void CompPanel::updateForMode (int m)
{
    const bool isVca = m == 1, isFet = m == 2;
    // Comme avant la refonte : grises (mais gardent leur valeur) hors VCA
    knee.setEnabled (isVca);
    detect.setEnabled (isVca);
    autoRelease.setEnabled (isVca);
    // All Buttons n'apparait qu'en FET
    allButtonsIcon.setVisible (isFet);
    // Les textes d'Attack / Release / Ratio dependent du modele
    for (auto* k : { &attack, &release })
        k->repaint();
    ratioReadout.repaint();
}

} // namespace ccb
