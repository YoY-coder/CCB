#include "TapePanel.h"
#include "ui/CCBGlyphs.h"

namespace ccb
{

namespace
{
    using IDs = TapeProcessor::IDs;
    juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
    const juce::Colour ember { 0xffff5a2c };
}

//==============================================================================
TapeScreen::TapeScreen (juce::AudioProcessorValueTreeState& s, const TapeProcessor& t, const ScopeTap* sc, juce::Colour a)
    : CCBInteractiveScreen (s, a, 60), tape (t), tap (sc),
      pSpeed (s.getRawParameterValue (IDs::speed)), pDrive (s.getRawParameterValue (IDs::drive)),
      pWow (s.getRawParameterValue (IDs::wow)), pFlutter (s.getRawParameterValue (IDs::flutter)),
      pHiss (s.getRawParameterValue (IDs::hiss)), pBypass (s.getRawParameterValue (IDs::bypass))
{
    bindDrag (IDs::drive, Axis::horizontal, false, 420.0f, "Drive");
    bindDrag (IDs::wow, Axis::vertical, false, 300.0f, "Wow");
    setTooltip (fr ("Glisser ↔ : Drive.  Glisser ↕ : Wow.  Shift = réglage fin, double-clic = défaut."));
}

void TapeScreen::tick (float dt)
{
    const int sp = (int) pSpeed->load();
    const float ips = sp == 0 ? 7.5f : (sp == 2 ? 30.0f : 15.0f);
    const bool running = pBypass->load() < 0.5f;
    motion += ((running ? 1.0f : 0.0f) - motion) * juce::jmin (1.0f, dt * 2.0f);

    const float wowDepth = pWow->load() * 0.01f, flutDepth = pFlutter->load() * 0.01f;
    const float wobble = 1.0f + 0.35f * wowDepth * tape.getWowDisplay()
                       + 0.06f * flutDepth * (rng.nextFloat() * 2.0f - 1.0f);
    angle += dt * motion * ips * 0.16f * wobble;
    wowPhase += dt * motion * (1.0f + 2.0f * wowDepth);
    // La bande passe de la bobine gauche a la droite, puis on "rembobine" doucement
    pack += dt * motion * ips * 0.0009f;
    if (pack > 1.0f) pack = 0.0f;

    if (tap != nullptr)
        tap->readEnvelope (env, maxPoints);
    float peak = 0.0f;
    for (int i = maxPoints - 20; i < maxPoints; ++i) peak = juce::jmax (peak, env[i]);
    glowLevel += (peak - glowLevel) * juce::jmin (1.0f, dt * 6.0f);
}

void TapeScreen::drawReel (juce::Graphics& g, juce::Point<float> c, float flangeR, float packR, float a)
{
    // Bande enroulee
    g.setColour (juce::Colour (0xff2a1d16));
    g.fillEllipse (juce::Rectangle<float> (packR * 2.0f, packR * 2.0f).withCentre (c));
    g.setColour (juce::Colour (0xff3a2a20));
    for (float rr = flangeR * 0.3f; rr < packR; rr += 5.0f)
        g.drawEllipse (juce::Rectangle<float> (rr * 2.0f, rr * 2.0f).withCentre (c), 0.5f);

    // Flasque transparente
    juce::Path flange;
    flange.addEllipse (juce::Rectangle<float> (flangeR * 2.0f, flangeR * 2.0f).withCentre (c));
    CCBLookAndFeel::strokeGlow (g, flange, accent.withAlpha (0.55f * (0.4f + 0.6f * motion)), 1.4f, 0.6f);
    for (int k = 0; k < 3; ++k)
    {
        const float sa = a + (float) k * juce::MathConstants<float>::twoPi / 3.0f;
        juce::Path win;
        win.addPieSegment (juce::Rectangle<float> (flangeR * 1.7f, flangeR * 1.7f).withCentre (c), sa + 0.35f, sa + 1.55f, 0.42f);
        g.setColour (accent.withAlpha (0.07f));
        g.fillPath (win);
        g.setColour (accent.withAlpha (0.35f));
        g.strokePath (win, juce::PathStrokeType (1.0f));
    }
    // Moyeu
    g.setColour (colours::panel);
    g.fillEllipse (juce::Rectangle<float> (flangeR * 0.34f, flangeR * 0.34f).withCentre (c));
    juce::Path hub;
    for (int k = 0; k < 3; ++k)
    {
        const float sa = a + (float) k * juce::MathConstants<float>::twoPi / 3.0f;
        hub.startNewSubPath (c.getPointOnCircumference (flangeR * 0.06f, sa));
        hub.lineTo (c.getPointOnCircumference (flangeR * 0.16f, sa));
    }
    CCBLookAndFeel::strokeGlow (g, hub, colours::text, 2.0f, 0.0f);
}

void TapeScreen::paintContent (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const float drive = pDrive->load() * 0.01f, wowDepth = pWow->load() * 0.01f, hiss = pHiss->load() * 0.01f;
    const float flangeR = r.getHeight() * 0.30f;
    const juce::Point<float> left (r.getX() + r.getWidth() * 0.24f, r.getY() + r.getHeight() * 0.44f);
    const juce::Point<float> right (r.getX() + r.getWidth() * 0.76f, left.y);
    const float packL = flangeR * (0.45f + 0.5f * (1.0f - pack)), packR = flangeR * (0.45f + 0.5f * pack);
    const float tapeY = r.getY() + r.getHeight() * 0.86f;
    const float headX = r.getCentreX();

    // Trajet de la bande : tangente sous chaque bobine, guides, tete au centre
    juce::Path path;
    path.startNewSubPath (left.x - packL * 0.2f, left.y + packL);
    path.lineTo (left.x - flangeR * 0.9f, tapeY);
    path.lineTo (right.x + flangeR * 0.9f, tapeY);
    path.lineTo (right.x + packR * 0.2f, right.y + packR);
    g.setColour (juce::Colour (0xff3a2a20));
    g.strokePath (path, juce::PathStrokeType (3.0f));

    drawReel (g, left, flangeR, packL, angle);
    drawReel (g, right, flangeR, packR, angle * 0.97f);

    // Forme d'onde imprimee sur la bande : de la tete vers la droite (le plus recent pres de la tete)
    const float x0 = headX + 14.0f, x1 = right.x + flangeR * 0.88f;
    const int sp = (int) pSpeed->load();
    const float pxPerPoint = sp == 0 ? 1.0f : (sp == 2 ? 4.0f : 2.0f);
    const float bandH = r.getHeight() * 0.075f;
    const float heat = juce::jlimit (0.0f, 1.0f, drive * (0.4f + 1.2f * glowLevel));
    const auto inkColour = accent.interpolatedWith (ember, heat);

    juce::Path wave;
    juce::Path waveBottom;
    int count = 0;
    for (float x = x0; x < x1 && count < maxPoints; x += pxPerPoint, ++count)
    {
        const float v = juce::jmin (1.0f, env[maxPoints - 1 - count] * 1.6f);
        const float u = (x - x0) / (x1 - x0);
        const float wobble = wowDepth * 6.0f * std::sin (wowPhase * 2.2f + u * 9.0f);
        const float yTop = tapeY + wobble - v * bandH, yBot = tapeY + wobble + v * bandH;
        if (count == 0) { wave.startNewSubPath (x, yTop); waveBottom.startNewSubPath (x, yBot); }
        else            { wave.lineTo (x, yTop); waveBottom.lineTo (x, yBot); }
    }
    g.setColour (inkColour.withAlpha (0.18f + 0.25f * heat));
    {
        juce::Path fill (wave);
        juce::Path rev;
        // Remplissage entre le haut et le bas de l'enveloppe
        for (int k = count - 1; k >= 0; --k)
        {
            const float x = x0 + (float) k * pxPerPoint;
            const float v = juce::jmin (1.0f, env[maxPoints - 1 - k] * 1.6f);
            const float u = (x - x0) / (x1 - x0);
            const float wobble = wowDepth * 6.0f * std::sin (wowPhase * 2.2f + u * 9.0f);
            fill.lineTo (x, tapeY + wobble + v * bandH);
        }
        fill.closeSubPath();
        g.fillPath (fill);
    }
    CCBLookAndFeel::strokeGlow (g, wave, inkColour, 1.3f, 0.6f + heat);
    CCBLookAndFeel::strokeGlow (g, waveBottom, inkColour.withAlpha (0.7f), 1.0f, 0.3f + heat);

    // Souffle : poussiere sur la bande
    if (hiss > 0.01f)
    {
        g.setColour (accent.withAlpha (0.35f));
        for (int k = 0; k < (int) (hiss * 70.0f); ++k)
            g.fillRect (x0 + rng.nextFloat() * (x1 - x0), tapeY - bandH + rng.nextFloat() * bandH * 2.0f, 1.2f, 1.2f);
    }

    // Tete de lecture, qui chauffe avec le drive
    auto head = juce::Rectangle<float> (24.0f, 30.0f).withCentre ({ headX, tapeY + 4.0f });
    g.setColour (colours::panel);
    g.fillRoundedRectangle (head, 3.0f);
    juce::Path hp;
    hp.addRoundedRectangle (head, 3.0f);
    CCBLookAndFeel::strokeGlow (g, hp, inkColour, 1.4f, 0.5f + 1.5f * heat);
    g.setColour (inkColour.withAlpha (0.5f + 0.5f * heat));
    g.fillRect (headX - 1.0f, head.getY() + 3.0f, 2.0f, 8.0f);

    // Legendes
    g.setFont (CCBLookAndFeel::monoFont (13.0f));
    g.setColour (colours::dim);
    const float ips = sp == 0 ? 7.5f : (sp == 2 ? 30.0f : 15.0f);
    g.drawText (juce::String (ips, ips < 10.0f ? 1 : 0) + " IPS", r.reduced (14.0f, 10.0f).withTrimmedBottom (22.0f),
                juce::Justification::bottomRight, false);
}

//==============================================================================
TapePanel::TapePanel (juce::AudioProcessorValueTreeState& s, const TapeProcessor& t, const ScopeTap* tap,
                      const juce::String& amountID)
    : CCBModuleLayout (s, "Tape", "magnetic memory unit", colours::cyan, amountID),
      screen (s, t, tap, colours::cyan),
      speedIcons (s, IDs::speed, { { "7.5", glyphs::tapeSpeed (1), fr ("7.5 ips : sombre et gras, grave gonflé") },
                                   { "15",  glyphs::tapeSpeed (2), fr ("15 ips : neutre") },
                                   { "30",  glyphs::tapeSpeed (3), fr ("30 ips : ouvert et précis") } }, colours::cyan),
      driveReadout (s, IDs::drive, "Drive", colours::cyan),
      wowReadout (s, IDs::wow, "Wow", colours::magenta),
      drive   (s, IDs::drive,   "Drive",   fr ("Saturation de la bande. Les aigus saturent avant les graves.")),
      tone    (s, IDs::tone,    "Tone",    fr ("Plus sombre <-> plus brillant (pivot 1 kHz)."), colours::cyan, true),
      wow     (s, IDs::wow,     "Wow",     fr ("Ondulation lente de la hauteur, irrégulière comme une vieille platine."), colours::magenta),
      flutter (s, IDs::flutter, "Flutter", fr ("Tremblement rapide de la hauteur (6 à 12 Hz)."), colours::magenta),
      hiss    (s, IDs::hiss,    "Hiss",    fr ("Souffle de bande, filtré selon la vitesse. 0 = coupé.")),
      mix     (s, IDs::mix,     "Mix",     fr ("Dosage entre le son d'origine et le son bande.")),
      wowRate (s, IDs::wowRate, "Wow Rate", fr ("Vitesse du wow (0.3 à 2 Hz)."), colours::magenta),
      stereoDrift (s, IDs::stereoDrift, "Drift", fr ("Décale le wow et le flutter entre gauche et droite : élargit et rend flou."), colours::magenta),
      autoGain (s, IDs::autoGain, "AUTO GAIN", fr ("Compense le volume : monter le Drive colore sans juste faire monter le niveau.")),
      oversampling (s, IDs::oversampling, "Oversampling", { "1x", "2x", "4x" },
                    fr ("Suréchantillonnage de la saturation : moins de repliement, plus de calcul. "
                        "1x : aucun délai. 2x et 4x : environ 1 ms de délai, compensé par le DAW."))
{
    TapeProcessor::addRandomRanges (getRandomizer());

    setScreen (screen);
    addHeaderItem (speedIcons, speedIcons.getPreferredWidth());
    addScreenOverlay (driveReadout, { 18, 12, 200, 56 });
    addScreenOverlay (wowReadout, { 230, 12, 200, 56 });

    for (auto* k : { &drive, &tone, &wow, &flutter, &hiss, &mix })
        knobRow.add (*k);

    drawer.addSection ("Modulation");
    drawer.addKnob (wowRate);
    drawer.addKnob (stereoDrift);
    drawer.addSection ("Saturation");
    drawer.addWide (autoGain, 30);
    drawer.addWide (oversampling, 50);
    setStandardDrawerFooter (IDs::output, IDs::bypass);

    footerText = [&t]
    {
        return fr ("latence ") + juce::String (t.getLatencySamples()) + fr (" éch.");
    };
}

} // namespace ccb
