// Tests DSP de CCB Granular : moteur de grains, enveloppe, gammes, samples embarques.

#include "TestCommon.h"
#include "dsp/granular/GranularEngine.h"

using namespace ccb::granular;

namespace
{
    int fails = 0;
    void check (bool ok, const juce::String& what)
    {
        std::printf ("  [%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
        if (! ok) ++fails;
    }

    constexpr double fs = 48000.0;
    constexpr int block = 256;

    /** Sinus pur a la frequence du Do 60 (261.63 Hz), mono ou stereo. */
    SampleData::Ptr makeSine (double seconds, int channels = 1, double freq = 261.6256)
    {
        SampleData::Ptr s = new SampleData();
        const int n = (int) (fs * seconds);
        s->audio.setSize (channels, n);
        for (int c = 0; c < channels; ++c)
            for (int i = 0; i < n; ++i)
                s->audio.setSample (c, i, (float) (0.5 * std::sin (juce::MathConstants<double>::twoPi * freq * i / fs)));
        s->sampleRate = fs;
        s->name = "sine.wav";
        s->computePeaks();
        return s;
    }

    GranularEngine::Settings baseSettings()
    {
        GranularEngine::Settings s;
        for (auto& l : s.lanes)
        {
            l.sizeMs = 80.0f; l.density = 40.0f; l.cloud = false;
            l.spray = 0.0f; l.spread = 0.0f; l.volumeDb = 0.0f; l.position = 0.4f;
            l.mute = true;   // chaque test active les lanes qu'il veut
        }
        s.env.attackMs = 5.0f; s.env.decayMs = 50.0f; s.env.sustain = 1.0f; s.env.releaseMs = 100.0f;
        s.env.curveA = s.env.curveD = s.env.curveR = 0.0f;
        return s;
    }

    /** Joue des notes et rend `seconds` secondes. Les notes sont relachees a releaseAt (s). */
    juce::AudioBuffer<float> play (GranularEngine& e, std::initializer_list<int> notes, double seconds, double releaseAt = 1.0e9)
    {
        const int total = (int) (seconds * fs);
        juce::AudioBuffer<float> out (2, total), buf (2, block);
        out.clear();
        bool released = false;
        for (int pos = 0; pos < total; pos += block)
        {
            juce::MidiBuffer midi;
            if (pos == 0)
                for (int n : notes) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
            if (! released && pos / fs >= releaseAt)
            {
                for (int n : notes) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
                released = true;
            }
            const int n = juce::jmin (block, total - pos);
            buf.setSize (2, n, false, false, true);
            e.process (buf, midi);
            for (int c = 0; c < 2; ++c)
                out.copyFrom (c, pos, buf, c, 0, n);
        }
        return out;
    }

    float rms (const juce::AudioBuffer<float>& b, int start, int len)
    {
        double acc = 0.0;
        for (int c = 0; c < 2; ++c)
            for (int i = start; i < start + len; ++i)
                acc += (double) b.getSample (c, i) * b.getSample (c, i);
        return (float) std::sqrt (acc / (2.0 * len));
    }

    /** Frequence par passages a zero montants (canal gauche). */
    double zeroCrossFreq (const juce::AudioBuffer<float>& b, int start, int len)
    {
        int crossings = 0;
        const float* d = b.getReadPointer (0);
        for (int i = start + 1; i < start + len; ++i)
            if (d[i - 1] <= 0.0f && d[i] > 0.0f) ++crossings;
        return crossings * fs / len;
    }

    bool finite (const juce::AudioBuffer<float>& b)
    {
        for (int c = 0; c < b.getNumChannels(); ++c)
            for (int i = 0; i < b.getNumSamples(); ++i)
                if (! std::isfinite (b.getSample (c, i))) return false;
        return true;
    }
}

int runGranularTests()
{
    std::printf ("CCB Granular\n");
    fails = 0;

    // --- Fonctions partagees ----------------------------------------------------
    check (scanSpeed (0.0f) == 0.0f && scanSpeed (0.04f) == 0.0f && scanSpeed (-0.04f) == 0.0f, "Scan : zone morte au centre (Arret)");
    check (std::abs (scanSpeed (1.0f) - 4.0f) < 1e-4f && std::abs (scanSpeed (-1.0f) + 4.0f) < 1e-4f, "Scan : x4 en butee, dans les deux sens");
    check (octaveProbability (0.0f) == 0.0f && std::abs (octaveProbability (1.0f) - 1.0f) < 1e-5f, "Octave : rien au centre, 100 % en butee");
    {
        bool ok = true;
        for (float c = -0.9f; c <= 0.9f; c += 0.1f)
            ok &= std::abs (curveForMidpoint (envCurve (0.5f, c)) - c) < 0.01f;
        check (ok, "Enveloppe : la poignee de courbe retrouve la courbe (inverse exacte)");
        check (std::abs (envCurve (0.3f, 0.0f) - 0.3f) < 1e-5f, "Enveloppe : courbe 0 = droite");
    }
    {
        const int major = effectiveScaleMask (1, 0);
        check (quantizeToScale (61.4f, 0, major) == 62.0f, "Gamme : 61.4 en Do majeur -> Re (62)");
        check (quantizeToScale (61.4f, 1, major) == 61.0f, "Gamme : tonique Do# -> 61 est dans la gamme");
        check (quantizeToScale (66.0f, 9, effectiveScaleMask (2, 0)) == 65.0f || quantizeToScale (66.0f, 9, effectiveScaleMask (2, 0)) == 67.0f,
               "Gamme : La mineur, Fa# arrondi sur Fa ou Sol");
        check (effectiveScaleMask (persoScaleIndex(), 0) == 1, "Gamme Perso vide : la tonique reste");
        check (scaleNames().size() == (int) scales().size() && noteNames().size() == 12, "Noms des gammes et des notes");
    }
    {
        bool ok = true;
        for (int w = 0; w < numWindows; ++w)
            ok &= GranularEngine::windowValue (w, 0.0f, 0.5f) < 0.02f && GranularEngine::windowValue (w, 1.0f, 0.5f) < 0.02f;
        check (ok, "Fenetres : nulles aux bords (pas de clic)");
        check (GranularEngine::windowValue (0, 0.5f, 0.5f) > 0.99f, "Fenetre Hann : 1 au sommet");
        check (GranularEngine::windowValue (0, 0.04f + 0.092f, 0.1f) > 0.99f, "Forme : sommet deplace vers l'attaque");
    }

    // --- Silence sans sample ----------------------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false;
        e.setSettings (s);
        e.prepare (fs, block);
        auto out = play (e, { 60 }, 0.5);
        check (out.getMagnitude (0, out.getNumSamples()) == 0.0f, "Sans sample : silence");
    }

    // --- Hauteur : la note jouee transpose les grains ---------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false;
        s.lanes[0].sizeMs = 200.0f; s.lanes[0].density = 10.0f;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (4.0));
        auto c4 = play (e, { 60 }, 1.0);
        const double f60 = zeroCrossFreq (c4, (int) (0.3 * fs), (int) (0.6 * fs));
        check (rms (c4, (int) (0.3 * fs), (int) (0.6 * fs)) > 0.05f, "Note 60 : le sample sonne");
        check (std::abs (f60 - 261.6) < 6.0, "Note 60 : hauteur d'origine (" + juce::String (f60, 1) + " Hz)");

        e.reset();
        auto c5 = play (e, { 72 }, 1.0);
        const double f72 = zeroCrossFreq (c5, (int) (0.3 * fs), (int) (0.6 * fs));
        check (std::abs (f72 - 523.3) < 10.0, "Note 72 : une octave plus haut (" + juce::String (f72, 1) + " Hz)");

        s.lanes[0].tuneSt = -12;
        e.setSettings (s);
        e.reset();
        auto t = play (e, { 72 }, 1.0);
        const double ft = zeroCrossFreq (t, (int) (0.3 * fs), (int) (0.6 * fs));
        check (std::abs (ft - 261.6) < 6.0, "Accord -12 st : retombe sur 261 Hz (" + juce::String (ft, 1) + " Hz)");
    }

    // --- Key coupe : hauteur fixe, un seul nuage pour un accord -------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false;
        s.lanes[0].key = false;
        s.lanes[0].sizeMs = 200.0f; s.lanes[0].density = 10.0f;   // grains en phase (voir le test de hauteur)
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (4.0));
        auto one = play (e, { 60 }, 1.0);
        e.reset();
        auto chord = play (e, { 72, 76, 79, 84 }, 1.0);
        const float r1 = rms (one, (int) (0.3 * fs), (int) (0.6 * fs));
        const float r4 = rms (chord, (int) (0.3 * fs), (int) (0.6 * fs));
        check (r1 > 0.05f && std::abs (r4 / r1 - 1.0f) < 0.25f,
               "Key coupe : un accord de 4 notes = un seul nuage (rapport " + juce::String (r4 / r1, 2) + ")");
        const double f = zeroCrossFreq (chord, (int) (0.3 * fs), (int) (0.6 * fs));
        check (std::abs (f - 261.6) < 6.0, "Key coupe : hauteur fixe quelle que soit la note (" + juce::String (f, 1) + " Hz)");
    }

    // --- Enveloppe : release jusqu'au silence ------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[1].mute = false;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (1, makeSine (4.0, 2));
        auto out = play (e, { 64 }, 1.2, 0.5);
        check (rms (out, (int) (0.3 * fs), (int) (0.15 * fs)) > 0.05f, "Lane 2 stereo : sonne pendant la note");
        check (out.getMagnitude ((int) (0.8 * fs), (int) (0.4 * fs)) < 1.0e-4f, "Release termine : silence");
        check (e.getActiveVoices() == 0, "Release termine : plus aucune voix active");
    }

    // --- Mute / solo ------------------------------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false; s.lanes[1].mute = false; s.lanes[1].solo = true;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (4.0));
        auto out = play (e, { 60 }, 0.6);
        check (out.getMagnitude ((int) (0.2 * fs), (int) (0.3 * fs)) < 1.0e-4f, "Solo sur une lane vide : la lane 1 se tait");
    }

    // --- Cas extremes : pas de NaN, niveau borne ---------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        for (auto& l : s.lanes)
        {
            l.mute = false; l.density = 200.0f; l.sizeMs = 2000.0f; l.cloud = true;
            l.spray = 1.0f; l.spread = 1.0f; l.reverse = 0.5f; l.randomCt = 1200.0f; l.octave = 1.0f;
            l.scan = 1.0f; l.window = 4; l.shape = 0.0f; l.pitch = 24;
        }
        s.voices = 16;
        e.setSettings (s);
        e.prepare (fs, block);
        for (int l = 0; l < numLanes; ++l)
            e.getBank().set (l, makeSine (0.5, 2, 1000.0));
        auto out = play (e, { 36, 48, 60, 72, 84, 96, 100, 40, 43, 47, 50, 53, 57, 62, 65, 67 }, 1.5);
        check (finite (out), "Extremes : aucune valeur NaN / infinie");
        check (out.getMagnitude (0, out.getNumSamples()) < 8.0f,
               "Extremes : niveau borne (crete " + juce::String (out.getMagnitude (0, out.getNumSamples()), 2) + ")");
    }

    // --- Tete de lecture : Scan, Freeze --------------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false;
        s.lanes[0].scan = 0.6f;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (8.0));
        play (e, { 60 }, 0.5);
        const float moved = e.getPlayhead (0);
        check (moved > 0.405f, "Scan : la tete avance pendant la note (" + juce::String (moved, 3) + ")");

        s.lanes[0].freeze = true;
        e.setSettings (s);
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer none;
        const float before = e.getPlayhead (0);
        for (int i = 0; i < 40; ++i) e.process (buf, none);
        check (std::abs (e.getPlayhead (0) - before) < 1.0e-6f, "Freeze : la tete ne bouge plus");

        s.lanes[0].freeze = false;
        e.setSettings (s);
        e.setPlayheadHeld (0, true);
        const float held = e.getPlayhead (0);
        for (int i = 0; i < 40; ++i) e.process (buf, none);
        check (std::abs (e.getPlayhead (0) - held) < 1.0e-6f, "Tete tenue a la souris : le Scan est suspendu");
        e.setPlayheadHeld (0, false);

        GranularEngine::GrainEvent ev[256];
        check (e.popGrainEvents (ev, 256) > 0, "Affichage : des grains sont signales a l'interface");
    }

    // --- Mono / Legato ------------------------------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false;
        s.mode = PlayMode::legato;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (4.0));
        play (e, { 60, 64, 67 }, 0.3);
        check (e.getActiveVoices() == 1, "Legato : une seule voix pour un accord");
    }

    // --- Sample embarque (FLAC) ---------------------------------------------------
    {
        auto s = makeSine (1.0, 2);
        juce::MemoryBlock flac;
        const bool enc = encodeEmbedded (*s, flac);
        auto back = enc ? loadEmbedded (flac, s->name, "") : nullptr;
        check (enc && back != nullptr && back->numFrames() == s->numFrames() && back->audio.getNumChannels() == 2,
               "Sample embarque : FLAC aller-retour (" + juce::String ((int) flac.getSize() / 1024) + " Ko)");
        if (back != nullptr)
        {
            float err = 0.0f;
            for (int i = 0; i < s->numFrames(); ++i)
                err = juce::jmax (err, std::abs (back->audio.getSample (0, i) - s->audio.getSample (0, i)));
            check (err < 1.0e-5f, "Sample embarque : fidele (ecart " + juce::String (err, 7) + ")");
            check (back->peaks.size() == (size_t) SampleData::numPeaks * 2, "Sample embarque : resume de forme d'onde");
        }
        check (formatManager().getNumKnownFormats() >= 4 && isSupportedFile (juce::File ("/x/boucle.MP3")),
               "Formats : WAV, AIFF, FLAC, MP3 acceptes");
    }

    std::printf ("  -> %d echec%s\n", fails, fails > 1 ? "s" : "");
    return fails;
}

// Rendu d'ecoute : le synthe de demonstration charge dans les trois lanes,
// un accord tenu 6 s (nappe), puis le meme avec Octave et Reverse.
int renderGranular (const juce::File& dir, const juce::AudioBuffer<float>& dry, double rate)
{
    auto render = [&] (const juce::String& name, auto&& tweak)
    {
        GranularEngine e;
        auto s = baseSettings();
        for (int l = 0; l < numLanes; ++l)
        {
            auto& L = s.lanes[(size_t) l];
            L.mute = false; L.volumeDb = -3.0f; L.cloud = true; L.spread = 0.6f; L.spray = 0.08f;
            L.position = 0.15f + 0.3f * (float) l; L.scan = 0.2f; L.sizeMs = 180.0f; L.density = 18.0f;
        }
        s.env.attackMs = 600.0f; s.env.releaseMs = 2000.0f; s.env.sustain = 0.8f;
        tweak (s);
        e.setSettings (s);
        e.prepare (rate, block);
        SampleData::Ptr smp = new SampleData();
        smp->audio.makeCopyOf (dry);
        smp->sampleRate = rate;
        smp->computePeaks();
        for (int l = 0; l < numLanes; ++l)
            e.getBank().set (l, smp);
        const int total = (int) (8.0 * rate);
        juce::AudioBuffer<float> out (2, total), buf (2, block);
        for (int pos = 0; pos < total; pos += block)
        {
            juce::MidiBuffer midi;
            if (pos == 0) for (int n : { 57, 60, 64 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 90), 0);
            if (pos / rate >= 6.0 && (pos - block) / rate < 6.0) for (int n : { 57, 60, 64 }) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
            const int n = juce::jmin (block, total - pos);
            buf.setSize (2, n, false, false, true);
            e.process (buf, midi);
            for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, buf, c, 0, n);
        }
        ccbtest::writeWav (dir.getChildFile (name), out, rate);
    };
    render ("granular_01_nappe.wav", [] (GranularEngine::Settings&) {});
    render ("granular_02_octaves_reverse.wav", [] (GranularEngine::Settings& s)
    {
        for (auto& L : s.lanes) { L.octave = 0.5f; L.reverse = 0.4f; L.randomCt = 30.0f; }
    });
    return 0;
}
