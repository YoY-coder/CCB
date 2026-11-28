#include "TransferCurveDisplay.h"
#include "ui/CCBLookAndFeel.h"

using Dist = ccb::DistortionProcessor;
namespace col = ccb::colours;

namespace { constexpr int curvePoints = 160; }

TransferCurveDisplay::TransferCurveDisplay (juce::AudioProcessorValueTreeState& state, Dist& d, juce::Colour acc)
    : dsp (d),
      pDrive (state.getRawParameterValue (Dist::IDs::drive)),
      pMode  (state.getRawParameterValue (Dist::IDs::mode)),
      pChar  (state.getRawParameterValue (Dist::IDs::character)),
      pBias  (state.getRawParameterValue (Dist::IDs::bias)),
      accent (acc)
{
    setOpaque (false);
    startTimerHz (30);
}

juce::Point<float> TransferCurveDisplay::toScreen (float x, float y) const
{
    // domaine affiche : entree -1..1, sortie -1.15..1.15
    constexpr float yr = 1.15f;
    return { screen.getX() + (x + 1.0f) * 0.5f * screen.getWidth(),
             screen.getCentreY() - juce::jlimit (-yr, yr, y) / yr * screen.getHeight() * 0.5f };
}

void TransferCurveDisplay::rebuild()
{
    screen = getLocalBounds().toFloat().reduced (10.0f, 12.0f);

    lastDrive = pDrive->load(); lastMode = pMode->load(); lastChar = pChar->load(); lastBias = pBias->load();
    const auto mode = static_cast<Dist::Mode> (juce::jlimit (0, Dist::numModes - 1, (int) lastMode));
    const float g   = Dist::driveToGain (lastDrive * 0.01f);
    const float c   = lastChar * 0.01f;
    const float off = Dist::biasToOffset (lastBias * 0.01f);

    float ys[curvePoints + 1];
    float peak = 0.0f;
    for (int i = 0; i <= curvePoints; ++i)
    {
        const float x = -1.0f + 2.0f * (float) i / (float) curvePoints;
        ys[i] = Dist::transfer (mode, c, g, off, x);
        peak = juce::jmax (peak, std::abs (ys[i]));
    }
    // la forme compte plus que le niveau (l'auto gain s'en charge) : la courbe tient dans l'ecran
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

void TransferCurveDisplay::timerCallback()
{
    const bool changed = ! juce::exactlyEqual (lastDrive, pDrive->load()) || ! juce::exactlyEqual (lastMode, pMode->load())
                      || ! juce::exactlyEqual (lastChar, pChar->load()) || ! juce::exactlyEqual (lastBias, pBias->load());
    if (changed)
        rebuild();
    else if (! ghost.isEmpty())
        ghost = curve; // la remanence s'eteint

    level = juce::jmax (juce::jmin (1.0f, dsp.takeInputLevel()), level * 0.86f);
    flicker = 0.88f + 0.12f * rng.nextFloat();
    repaint();
}

void TransferCurveDisplay::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();

    // ecran
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0a0810), r.getCentreX(), r.getCentreY(),
                                             juce::Colour (0xff030205), r.getX(), r.getY(), true));
    g.fillRoundedRectangle (r, 5.0f);

    // grille
    g.setColour (accent.withAlpha (0.07f));
    for (float v : { -0.5f, 0.5f })
    {
        g.drawLine ({ toScreen (v, -1.15f), toScreen (v, 1.15f) }, 1.0f);
        g.drawLine ({ toScreen (-1.0f, v), toScreen (1.0f, v) }, 1.0f);
    }
    g.setColour (accent.withAlpha (0.14f));
    g.drawLine ({ toScreen (0.0f, -1.15f), toScreen (0.0f, 1.15f) }, 1.0f);
    g.drawLine ({ toScreen (-1.0f, 0.0f), toScreen (1.0f, 0.0f) }, 1.0f);

    // diagonale de reference : le signal propre
    {
        juce::Path diag;
        diag.startNewSubPath (toScreen (-1.0f, -1.0f));
        diag.lineTo (toScreen (1.0f, 1.0f));
        juce::Path dashed;
        const float dashes[] = { 3.0f, 5.0f };
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, diag, dashes, 2);
        g.setColour (col::dim.withAlpha (0.3f));
        g.fillPath (dashed);
    }

    // remanence du phosphore + aberration chromatique (violet de la famille)
    g.setColour (accent.withAlpha (0.12f * flicker));
    g.strokePath (ghost, juce::PathStrokeType (2.0f));
    g.setColour (col::magenta.withAlpha (0.28f * flicker));
    g.strokePath (curve, juce::PathStrokeType (1.4f), juce::AffineTransform::translation (1.6f, 0.8f));

    // courbe neon
    g.setColour (accent.withAlpha (0.10f * flicker));
    g.strokePath (curve, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent.withAlpha (0.28f * flicker));
    g.strokePath (curve, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent.interpolatedWith (juce::Colours::white, 0.35f).withAlpha (flicker));
    g.strokePath (curve, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // le signal reel : deux points sur la courbe, aux cretes du niveau d'entree
    if (level > 0.003f)
    {
        const auto mode = static_cast<Dist::Mode> (juce::jlimit (0, Dist::numModes - 1, (int) lastMode));
        const float gain = Dist::driveToGain (lastDrive * 0.01f), off = Dist::biasToOffset (lastBias * 0.01f);
        for (float x : { -level, level })
        {
            const auto p = toScreen (x, Dist::transfer (mode, lastChar * 0.01f, gain, off, x) * displayScale);
            g.setColour (accent.withAlpha (0.25f));
            g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (p));
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.fillEllipse (juce::Rectangle<float> (4.5f, 4.5f).withCentre (p));
        }
    }

    // lignes de balayage + bord
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    for (float y = r.getY() + 1.0f; y < r.getBottom(); y += 2.0f)
        g.fillRect (r.getX(), y, r.getWidth(), 0.8f);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);

    // legendes
    g.setFont (ccb::CCBLookAndFeel::monoFont (13.0f));
    g.setColour (accent.withAlpha (0.75f));
    const auto modeName = Dist::modeNames()[juce::jlimit (0, Dist::numModes - 1, (int) lastMode)].toUpperCase();
    g.drawText (modeName, r.reduced (10.0f, 6.0f), juce::Justification::topLeft, false);
    g.setColour (col::dim.withAlpha (0.8f));
    g.drawText ("+" + juce::String (lastDrive * 0.36f, 1) + " dB", r.reduced (10.0f, 6.0f), juce::Justification::topRight, false);
    g.drawText (juce::String::fromUTF8 ("ENTRÉE → SORTIE"), r.reduced (10.0f, 6.0f), juce::Justification::bottomRight, false);
}
