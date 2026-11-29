// Tests DSP des utilitaires de CCB Rack : EQ 4 bandes, Multiband, pad XY.

#include "dsp/EqProcessor.h"
#include "dsp/MultibandProcessor.h"
#include "dsp/XyProcessor.h"
#include <cmath>
#include <cstdio>

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
    if (! ok) ++failures;
}

juce::AudioBuffer<float> sine (double fs, float hz, float amp, int len)
{
    juce::AudioBuffer<float> b (2, len);
    for (int i = 0; i < len; ++i)
    {
        const float v = amp * std::sin (juce::MathConstants<float>::twoPi * hz * (float) i / (float) fs);
        b.setSample (0, i, v);
        b.setSample (1, i, v);
    }
    return b;
}

double rmsDb (const juce::AudioBuffer<float>& b, int start)
{
    double acc = 0.0; int n = 0;
    for (int c = 0; c < 2; ++c)
        for (int i = start; i < b.getNumSamples(); ++i) { const double v = b.getSample (c, i); acc += v * v; ++n; }
    return 10.0 * std::log10 (std::max (acc / std::max (1, n), 1.0e-24));
}

template <typename P>
void runBlocks (P& p, juce::AudioBuffer<float>& b, int block = 256)
{
    for (int pos = 0; pos < b.getNumSamples(); pos += block)
    {
        const int len = juce::jmin (block, b.getNumSamples() - pos);
        juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), 2, pos, len);
        p.process (view);
    }
}

/** Gain (dB) de l'EQ a une frequence, signal faible (la couleur console ne compte pas). */
double eqGainDb (const ccb::EqProcessor::Settings& s, float hz)
{
    const double fs = 48000.0;
    ccb::EqProcessor eq;
    eq.setSettings (s);
    eq.prepare (fs, 256);
    auto in = sine (fs, hz, 0.01f, (int) fs);
    auto out = in;
    runBlocks (eq, out);
    return rmsDb (out, (int) fs / 2) - rmsDb (in, (int) fs / 2);
}

bool allFinite (const juce::AudioBuffer<float>& b, float maxAbs)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > maxAbs)
                return false;
    return true;
}

void testEq()
{
    using EQ = ccb::EqProcessor;
    std::printf ("\nEQ 4 bandes\n");
    EQ::Settings flat;
    double worst = 0.0;
    for (float hz : { 40.0f, 200.0f, 1000.0f, 5000.0f, 15000.0f })
        worst = std::max (worst, std::abs (eqGainDb (flat, hz)));
    check (worst < 0.1, "a plat : ecart max " + juce::String (worst, 3) + " dB");

    EQ::Settings bell; bell.b1Hz = 1000.0f; bell.b1Db = 6.0f; bell.b1Q = 1.0f;
    const double g = eqGainDb (bell, 1000.0f);
    check (std::abs (g - 6.0) < 0.3, "cloche +6 dB a 1 kHz : " + juce::String (g, 2) + " dB");
    const double far = eqGainDb (bell, 50.0f);
    check (std::abs (far) < 0.3, "cloche : 50 Hz intact (" + juce::String (far, 2) + " dB)");

    EQ::Settings cut; cut.b2Hz = 3000.0f; cut.b2Db = -9.0f;
    const double c2 = eqGainDb (cut, 3000.0f);
    check (std::abs (c2 + 9.0) < 0.4, "cloche -9 dB a 3 kHz : " + juce::String (c2, 2) + " dB");

    EQ::Settings lc12; lc12.lcHz = 200.0f;
    EQ::Settings lc24 = lc12; lc24.lcSteep = true;
    const double a12 = eqGainDb (lc12, 50.0f), a24 = eqGainDb (lc24, 50.0f);
    check (a12 < -20.0 && a12 > -28.0, "coupe-bas 12 dB/oct, 2 octaves sous la coupure : " + juce::String (a12, 1) + " dB");
    check (a24 < -44.0 && a24 > -52.0, "coupe-bas 24 dB/oct, 2 octaves sous la coupure : " + juce::String (a24, 1) + " dB");
    EQ::Settings hc; hc.hcHz = 4000.0f; hc.hcSteep = true;
    const double h = eqGainDb (hc, 16000.0f);
    check (h < -40.0, "coupe-haut 24 dB/oct, 2 octaves au-dessus : " + juce::String (h, 1) + " dB");

    // La courbe affichee correspond au son
    EQ::Settings mix; mix.lcHz = 80.0f; mix.b1Hz = 300.0f; mix.b1Db = -4.0f; mix.b2Hz = 4000.0f; mix.b2Db = 5.0f; mix.b2Q = 1.5f;
    double maxErr = 0.0;
    for (float hz : { 60.0f, 300.0f, 1000.0f, 4000.0f, 8000.0f })
        maxErr = std::max (maxErr, std::abs (eqGainDb (mix, hz) - (double) EQ::responseDb (mix, hz)));
    check (maxErr < 0.5, "courbe affichee = reponse mesuree (ecart max " + juce::String (maxErr, 2) + " dB)");

    // Coupe : sortie = entree exacte
    EQ::Settings off = bell; off.on = false;
    ccb::EqProcessor eq; eq.setSettings (off); eq.prepare (48000.0, 256);
    auto in = sine (48000.0, 440.0f, 0.5f, 4800);
    auto out = in; runBlocks (eq, out);
    float diff = 0.0f;
    for (int i = 0; i < in.getNumSamples(); ++i) diff = std::max (diff, std::abs (out.getSample (0, i) - in.getSample (0, i)));
    check (juce::exactlyEqual (diff, 0.0f), "EQ coupe : sortie identique a l'entree");
}

void testMultiband()
{
    using MB = ccb::MultibandProcessor;
    std::printf ("\nMultiband\n");
    const double fs = 48000.0;

    // Coupe : intact
    {
        MB mb; MB::Settings s; s.on = false; mb.setSettings (s); mb.prepare (fs, 256);
        auto in = sine (fs, 440.0f, 0.5f, 4800);
        auto out = in; runBlocks (mb, out);
        float diff = 0.0f;
        for (int i = 0; i < in.getNumSamples(); ++i) diff = std::max (diff, std::abs (out.getSample (0, i) - in.getSample (0, i)));
        check (juce::exactlyEqual (diff, 0.0f), "coupe : sortie identique a l'entree");
    }

    // Amount 0 : la separation en bandes se recombine a plat
    {
        double worst = 0.0;
        for (float hz : { 50.0f, 120.0f, 600.0f, 2500.0f, 9000.0f })
        {
            MB mb; MB::Settings s; s.on = true; s.amount = 0.0f; mb.setSettings (s); mb.prepare (fs, 256);
            auto in = sine (fs, hz, 0.3f, (int) fs);
            auto out = in; runBlocks (mb, out);
            worst = std::max (worst, std::abs (rmsDb (out, (int) fs / 2) - rmsDb (in, (int) fs / 2)));
        }
        check (worst < 0.2, "Amount 0 : bandes recombinees a plat (ecart max " + juce::String (worst, 3) + " dB)");
    }

    // Plage dynamique : fort / faible a 30 dB d'ecart, ecart reduit (OTT bien plus que Classic)
    auto spread = [fs] (float style)
    {
        double lv[2];
        int k = 0;
        for (float amp : { 0.5f, 0.0158f })
        {
            MB mb; MB::Settings s; s.on = true; s.amount = 1.0f; s.style = style; mb.setSettings (s); mb.prepare (fs, 256);
            auto b = sine (fs, 1000.0f, amp, (int) fs);
            runBlocks (mb, b);
            lv[k++] = rmsDb (b, (int) fs / 2);
        }
        return lv[0] - lv[1];
    };
    const double classic = spread (0.0f), ott = spread (1.0f);
    check (classic < 28.0 && classic > 15.0, "Classic : 30 dB d'ecart -> " + juce::String (classic, 1) + " dB");
    check (ott < 12.0, "OTT : 30 dB d'ecart -> " + juce::String (ott, 1) + " dB");

    // Robustesse : signal tres fort, tous les styles
    bool ok = true;
    for (float st : { 0.0f, 0.5f, 1.0f })
        for (float t : { 0.0f, 1.0f })
        {
            MB mb; MB::Settings s; s.on = true; s.amount = 1.0f; s.style = st; s.time = t; s.inputDb = 24.0f; s.outputDb = 0.0f;
            mb.setSettings (s); mb.prepare (fs, 256);
            auto b = sine (fs, 80.0f, 1.0f, (int) fs / 2);
            runBlocks (mb, b, 97);
            ok &= allFinite (b, 24.0f);
        }
    check (ok, "entree +24 dB, tous les styles et temps : sortie finie et bornee");
}

void testXy()
{
    using XY = ccb::XyProcessor;
    std::printf ("\nPad XY\n");
    const double fs = 48000.0;

    auto w = XY::weightsFor (0.0f, 0.0f);
    check (juce::exactlyEqual (w.clean, 1.0f), "coin bas gauche = Clean");
    w = XY::weightsFor (0.0f, 1.0f);
    check (juce::exactlyEqual (w.warm, 1.0f), "coin haut gauche = Warm");
    w = XY::weightsFor (1.0f, 1.0f);
    check (juce::exactlyEqual (w.vintage, 1.0f), "coin haut droit = Vintage");
    w = XY::weightsFor (1.0f, 0.0f);
    check (juce::exactlyEqual (w.thin, 1.0f), "coin bas droit = Thin");

    {
        XY xy; xy.setPosition (0.0f, 0.0f); xy.prepare (fs, 256);
        auto in = sine (fs, 220.0f, 0.4f, (int) fs / 2);
        auto out = in; runBlocks (xy, out);
        float diff = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < in.getNumSamples(); ++i) diff = std::max (diff, std::abs (out.getSample (c, i) - in.getSample (c, i)));
        check (diff < 1.0e-6f, "Clean : aucun effet (ecart " + juce::String (diff, 9) + ")");
    }

    const char* names[] = { "Warm", "Vintage", "Thin", "milieu" };
    const float pos[][2] = { { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f }, { 0.5f, 0.5f } };
    for (int k = 0; k < 4; ++k)
    {
        XY xy; xy.setPosition (pos[k][0], pos[k][1]); xy.prepare (fs, 256);
        auto in = sine (fs, 220.0f, 0.4f, (int) fs);
        auto out = in; runBlocks (xy, out);
        const double d = rmsDb (out, (int) fs / 2) - rmsDb (in, (int) fs / 2);
        double diff = 0.0;
        for (int i = 0; i < in.getNumSamples(); ++i) diff += std::abs (out.getSample (0, i) - in.getSample (0, i));
        check (allFinite (out, 4.0f) && std::abs (d) < 8.0 && diff > 1.0,
               juce::String (names[k]) + " : colore le son, niveau " + juce::String (d, 1) + " dB");
    }

    // Deplacement continu du point : pas d'explosion
    {
        XY xy; xy.prepare (fs, 256);
        auto b = sine (fs, 110.0f, 0.7f, (int) fs * 2);
        int blocks = 0;
        for (int pos2 = 0; pos2 < b.getNumSamples(); pos2 += 256, ++blocks)
        {
            const float t = (float) blocks * 0.02f;
            xy.setPosition (0.5f + 0.5f * std::sin (t), 0.5f + 0.5f * std::cos (t * 1.3f));
            juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), 2, pos2, juce::jmin (256, b.getNumSamples() - pos2));
            xy.process (view);
        }
        check (allFinite (b, 4.0f), "point deplace en continu sur tout le pad : sortie finie");
    }
}
} // namespace

int runRackTests()
{
    failures = 0;
    std::printf ("\nCCB Tests - Rack (EQ, Multiband, pad XY)\n");
    testEq();
    testMultiband();
    testXy();
    std::printf ("[Rack] %d echec%s\n", failures, failures > 1 ? "s" : "");
    return failures;
}
