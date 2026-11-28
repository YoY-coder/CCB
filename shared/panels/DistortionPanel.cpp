#include "DistortionPanel.h"
#include "ui/CCBGlyphs.h"

namespace ccb
{

namespace
{
    using Dist = DistortionProcessor;
    using IDs = Dist::IDs;
    juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
    constexpr int curvePoints = 160;
}

//==============================================================================
DistortionScreen::DistortionScreen (juce::AudioProcessorValueTreeState& s, Dist& d, const ScopeTap* t, juce::Colour a)
    : CCBInteractiveScreen (s, a, 30), dsp (d), tap (t),
      pDrive (s.getRawParameterValue (IDs::drive)), pMode (s.getRawParameterValue (IDs::mode)),
      pChar (s.getRawParameterValue (IDs::character)), pBias (s.getRawParameterValue (IDs::bias))
{
    bindDrag (IDs::drive, Axis::horizontal, false, 420.0f, "Drive");
    bindDrag (IDs::character, Axis::vertical, false, 320.0f, "Character");
    bindDrag (IDs::bias, Axis::horizontal, true, 420.0f, "Bias");
    setTooltip (fr ("Glisser ↔ : Drive.  Glisser ↕ : Character.  Alt + glisser : Bias.  Shift = fin, double-clic = défaut."));
}

juce::Rectangle<float> DistortionScreen::plot() const
{
    // Zone carree centree (la courbe garde ses proportions)
    auto r = getLocalBounds().toFloat().reduced (20.0f, 26.0f);
    const float s = juce::jmin (r.getWidth() * 0.62f, r.getHeight());
    return r.withSizeKeepingCentre (s * 1.25f, s);
}

juce::Point<float> DistortionScreen::toScreen (float x, float y) const
{
    constexpr float yr = 1.15f;
    const auto p = plot();
    return { p.getX() + (x + 1.0f) * 0.5f * p.getWidth(),
             p.getCentreY() - juce::jlimit (-yr, yr, y) / yr * p.getHeight() * 0.5f };
}

void DistortionScreen::rebuild()
{
    lastDrive = pDrive->load(); lastMode = pMode->load(); lastChar = pChar->load(); lastBias = pBias->load();
    const auto mode = static_cast<Dist::Mode> (juce::jlimit (0, Dist::numModes - 1, (int) lastMode));
    const float g = Dist::driveToGain (lastDrive * 0.01f), c = lastChar * 0.01f, off = Dist::biasToOffset (lastBias * 0.01f);

    float ys[curvePoints + 1];
    float peak = 0.0f;
    for (int i = 0; i <= curvePoints; ++i)
    {
        ys[i] = Dist::transfer (mode, c, g, off, -1.0f + 2.0f * (float) i / (float) curvePoints);
        peak = juce::jmax (peak, std::abs (ys[i]));
    }
    // La forme compte plus que le niveau (l'auto gain s'en charge) : la courbe tient dans l'ecran
    displayScale = peak > 1.05f ? 1.05f / peak : 1.0f;

    ghost = curve;
    curve.clear();
    for (int i = 0; i <= curvePoints; ++i)
    {
        const auto p = toScreen (-1.0f + 2.0f * (float) i / (float) curvePoints, ys[i] * displayScale);
        if (i == 0) curve.startNewSubPath (p); else curve.lineTo (p);
    }
    if (ghost.isEmpty()) ghost = curve;
}

void DistortionScreen::tick (float)
{
    const bool changed = ! juce::exactlyEqual (lastDrive, pDrive->load()) || ! juce::exactlyEqual (lastMode, pMode->load())
                      || ! juce::exactlyEqual (lastChar, pChar->load()) || ! juce::exactlyEqual (lastBias, pBias->load())
                      || curve.isEmpty();
    if (changed) rebuild();
    else ghost = curve;   // la remanence s'eteint

    level = juce::jmax (juce::jmin (1.0f, dsp.takeInputLevel()), level * 0.86f);
    flicker = 0.9f + 0.1f * rng.nextFloat();
    if (tap != nullptr) tap->readLatest (scope, scopeSamples);
}

void DistortionScreen::paintContent (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const auto p = plot();

    // --- Fond : oscilloscope de la sortie (declenche sur un passage par zero montant)
    {
        int start = 0;
        for (int i = 1; i < scopeSamples / 3; ++i)
            if (scope[i - 1] <= 0.0f && scope[i] > 0.0f) { start = i; break; }
        const int n = scopeSamples - scopeSamples / 3;
        juce::Path osc;
        for (int i = 0; i < n; ++i)
        {
            const float x = r.getX() + 10.0f + (r.getWidth() - 20.0f) * (float) i / (float) (n - 1);
            const float y = r.getCentreY() - juce::jlimit (-1.2f, 1.2f, scope[start + i]) * r.getHeight() * 0.38f;
            if (i == 0) osc.startNewSubPath (x, y); else osc.lineTo (x, y);
        }
        g.setColour (accent.withAlpha (0.10f));
        g.strokePath (osc, juce::PathStrokeType (4.0f));
        g.setColour (accent.withAlpha (0.22f));
        g.strokePath (osc, juce::PathStrokeType (1.2f));
    }

    // --- Grille et diagonale du signal propre
    g.setColour (accent.withAlpha (0.08f));
    for (float v : { -0.5f, 0.5f })
    {
        g.drawLine ({ toScreen (v, -1.15f), toScreen (v, 1.15f) }, 1.0f);
        g.drawLine ({ toScreen (-1.0f, v), toScreen (1.0f, v) }, 1.0f);
    }
    g.setColour (accent.withAlpha (0.16f));
    g.drawLine ({ toScreen (0.0f, -1.15f), toScreen (0.0f, 1.15f) }, 1.0f);
    g.drawLine ({ toScreen (-1.0f, 0.0f), toScreen (1.0f, 0.0f) }, 1.0f);
    {
        juce::Path diag, dashed;
        diag.startNewSubPath (toScreen (-1.0f, -1.0f));
        diag.lineTo (toScreen (1.0f, 1.0f));
        const float dashes[] = { 3.0f, 5.0f };
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, diag, dashes, 2);
        g.setColour (colours::dim.withAlpha (0.3f));
        g.fillPath (dashed);
    }

    // --- Courbe neon : remanence, aberration chromatique, halo
    g.setColour (accent.withAlpha (0.12f * flicker));
    g.strokePath (ghost, juce::PathStrokeType (2.0f));
    g.setColour (colours::magenta.withAlpha (0.28f * flicker));
    g.strokePath (curve, juce::PathStrokeType (1.6f), juce::AffineTransform::translation (2.0f, 1.0f));
    g.setColour (accent.withAlpha (0.10f * flicker));
    g.strokePath (curve, juce::PathStrokeType (12.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent.withAlpha (0.28f * flicker));
    g.strokePath (curve, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent.interpolatedWith (juce::Colours::white, 0.35f).withAlpha (flicker));
    g.strokePath (curve, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // --- Le signal reel : deux points aux cretes du niveau d'entree
    if (level > 0.003f)
    {
        const auto mode = static_cast<Dist::Mode> (juce::jlimit (0, Dist::numModes - 1, (int) lastMode));
        const float gain = Dist::driveToGain (lastDrive * 0.01f), off = Dist::biasToOffset (lastBias * 0.01f);
        for (float x : { -level, level })
        {
            const auto pt = toScreen (x, Dist::transfer (mode, lastChar * 0.01f, gain, off, x) * displayScale);
            g.setColour (accent.withAlpha (0.25f));
            g.fillEllipse (juce::Rectangle<float> (18.0f, 18.0f).withCentre (pt));
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (pt));
        }
    }

    // --- Legendes
    g.setFont (CCBLookAndFeel::monoFont (13.0f));
    g.setColour (colours::dim.withAlpha (0.8f));
    g.drawText ("+" + juce::String (lastDrive * 0.36f, 1) + " dB", p.withTrimmedTop (p.getHeight() - 18.0f).translated (0.0f, 20.0f),
                juce::Justification::centredLeft, false);
    g.drawText (fr ("ENTRÉE → SORTIE"), p.withTrimmedTop (p.getHeight() - 18.0f).translated (0.0f, 20.0f),
                juce::Justification::centredRight, false);
}

//==============================================================================
DistortionPanel::DistortionPanel (juce::AudioProcessorValueTreeState& s, Dist& d, const ScopeTap* tap, const juce::String& amountID)
    : CCBModuleLayout (s, "Distortion", "harmonic damage unit", colours::ember, amountID),
      screen (s, d, tap, colours::ember),
      modeIcons (s, IDs::mode, { { "Soft",  glyphs::distortionMode (0), fr ("saturation douce et ronde") },
                                 { "Tube",  glyphs::distortionMode (1), fr ("asymétrique, harmoniques paires, chaud") },
                                 { "Diode", glyphs::distortionMode (2), fr ("écrêtage plus dur, mordant") },
                                 { "Fuzz",  glyphs::distortionMode (3), fr ("presque carré, gras et baveux") },
                                 { "Fold",  glyphs::distortionMode (4), fr ("repliement d'onde, métallique") } }, colours::ember),
      driveReadout (s, IDs::drive, "Drive", colours::ember),
      characterReadout (s, IDs::character, "Character", colours::ember),
      biasReadout (s, IDs::bias, "Bias  (Alt)", colours::magenta, 22.0f),
      drive     (s, IDs::drive,     "Drive",     fr ("Gain avant la saturation (jusqu'à +36 dB)."), colours::ember),
      character (s, IDs::character, "Character", fr ("Dureté de la courbe : plus rond <-> plus agressif."), colours::ember),
      tight     (s, IDs::tight,     "Tight",     fr ("Passe-haut avant la saturation (20 à 500 Hz) : le grave reste net."), colours::ember),
      tone      (s, IDs::tone,      "Tone",      fr ("Plus sombre <-> plus brillant après la saturation."), colours::ember, true),
      mix       (s, IDs::mix,       "Mix",       fr ("Dosage entre le son d'origine et le son distordu."), colours::ember),
      bias      (s, IDs::bias,      "Bias",      fr ("Asymétrie : décentre la courbe, ajoute des harmoniques paires."), colours::magenta, true),
      downsample (s, IDs::downsample, "Downsample", fr ("Échantillonneur-bloqueur : grain numérique lo-fi. Off à 0."), colours::ember),
      lowpass   (s, IDs::lowpass,   "Lowpass",   fr ("Passe-bas final (2 à 20 kHz)."), colours::ember),
      autoGain  (s, IDs::autoGain,  "AUTO GAIN", fr ("Garde un volume perçu constant quand on monte le Drive."), colours::ember),
      oversampling (s, IDs::oversampling, "Oversampling", Dist::oversamplingNames(),
                    fr ("Suréchantillonnage : moins de repliement, plus de calcul et un petit délai compensé par le DAW."), colours::ember)
{
    Dist::addRandomRanges (getRandomizer());

    setScreen (screen);
    addHeaderItem (modeIcons, modeIcons.getPreferredWidth());
    addScreenOverlay (driveReadout, { 18, 12, 190, 56 });
    addScreenOverlay (characterReadout, { 18, 74, 190, 56 });
    addScreenOverlay (biasReadout, { 18, 136, 150, 42 });

    for (auto* k : { &drive, &character, &tight, &tone, &mix })
        knobRow.add (*k);

    drawer.addSection ("Couleur");
    drawer.addKnob (bias);
    drawer.addKnob (downsample);
    drawer.addKnob (lowpass);
    drawer.addSection ("Moteur");
    drawer.addWide (autoGain, 30);
    drawer.addWide (oversampling, 50);
    setStandardDrawerFooter (IDs::output, IDs::bypass);

    footerText = [&d] { return fr ("latence ") + juce::String (d.getLatencySamples()) + fr (" éch."); };
}

} // namespace ccb
