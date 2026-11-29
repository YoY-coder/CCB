#include "GranularEngine.h"
#include <cmath>

namespace ccb::granular
{

namespace
{
    constexpr int tableSize = 1024;

    /** Tables des 5 fenetres de grain (forme symetrique, avant deformation). */
    struct WindowTables
    {
        std::array<std::array<float, tableSize + 2>, numWindows> t {};

        WindowTables()
        {
            const float g0 = std::exp (-0.5f * std::pow (0.5f / 0.16f, 2.0f));
            for (int i = 0; i <= tableSize + 1; ++i)
            {
                const float x = juce::jmin (1.0f, (float) i / (float) tableSize);
                t[0][(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * x);
                t[1][(size_t) i] = juce::jmax (0.0f, (std::exp (-0.5f * std::pow ((x - 0.5f) / 0.16f, 2.0f)) - g0) / (1.0f - g0));
                t[2][(size_t) i] = 1.0f - std::abs (2.0f * x - 1.0f);
                t[3][(size_t) i] = juce::jlimit (0.0f, 1.0f, juce::jmin (x, 1.0f - x) * 5.0f);
                // Percu : attaque tres courte, decroissance exponentielle, fondu final
                t[4][(size_t) i] = juce::jmin (1.0f, x * 60.0f) * std::exp (-x * 4.5f) * juce::jmin (1.0f, (1.0f - x) * 20.0f);
            }
        }
    };

    const WindowTables& windowTables()
    {
        static const WindowTables w;
        return w;
    }

    inline float readHermite (const float* d, int frames, double pos) noexcept
    {
        const int i = (int) std::floor (pos);
        const float f = (float) (pos - i);
        float xm1, x0, x1, x2;
        if (i >= 1 && i + 2 < frames)
        {
            xm1 = d[i - 1]; x0 = d[i]; x1 = d[i + 1]; x2 = d[i + 2];
        }
        else
        {
            auto at = [d, frames] (int k) { return (k >= 0 && k < frames) ? d[k] : 0.0f; };
            xm1 = at (i - 1); x0 = at (i); x1 = at (i + 1); x2 = at (i + 2);
        }
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }

    inline double wrap01 (double x) noexcept { return x - std::floor (x); }

    inline float load (const std::atomic<float>* p, float fallback) noexcept
    {
        return p != nullptr ? p->load (std::memory_order_relaxed) : fallback;
    }
}

//==============================================================================
float GranularEngine::windowValue (int window, float t, float shape) noexcept
{
    window = juce::jlimit (0, numWindows - 1, window);
    t = juce::jlimit (0.0f, 1.0f, t);
    // Forme : deplace le sommet de la fenetre (0 = attaque seche, 1 = attaque lente)
    const float peak = 0.04f + 0.92f * juce::jlimit (0.0f, 1.0f, shape);
    const float u = t < peak ? 0.5f * t / peak : 0.5f + 0.5f * (t - peak) / (1.0f - peak);
    const float x = u * (float) tableSize;
    const int i = (int) x;
    const float f = x - (float) i;
    const auto& tab = windowTables().t[(size_t) window];
    return tab[(size_t) i] + f * (tab[(size_t) i + 1] - tab[(size_t) i]);
}

//==============================================================================
void GranularEngine::Env::configure (const Envelope& e, double fs) noexcept
{
    auto inc = [fs] (float ms, float minMs) { return 1.0f / (float) (juce::jmax (minMs, ms) * 0.001 * fs); };
    incA = inc (e.attackMs, 1.0f);
    incH = e.holdMs <= 0.0f ? 1.0f : inc (e.holdMs, 0.1f);
    incD = inc (e.decayMs, 1.0f);
    incR = inc (e.releaseMs, 2.0f);
    sus = juce::jlimit (0.0f, 1.0f, e.sustain);
    cA = e.curveA; cD = e.curveD; cR = e.curveR;
}

float GranularEngine::Env::next() noexcept
{
    switch (stage)
    {
        case Stage::idle:
            level = 0.0f;
            break;
        case Stage::attack:
            t += incA;
            if (t >= 1.0f) { level = 1.0f; stage = Stage::hold; t = 0.0f; }
            else level = start + (1.0f - start) * envCurve (t, cA);
            break;
        case Stage::hold:
            level = 1.0f;
            t += incH;
            if (t >= 1.0f) { stage = Stage::decay; t = 0.0f; }
            break;
        case Stage::decay:
            t += incD;
            if (t >= 1.0f) { level = sus; stage = Stage::sustain; t = 0.0f; }
            else level = 1.0f - (1.0f - sus) * envCurve (t, cD);
            break;
        case Stage::sustain:
            level += 0.002f * (sus - level);   // suit le reglage de sustain sans saut
            break;
        case Stage::release:
            t += incR;
            if (t >= 1.0f) { level = 0.0f; stage = Stage::idle; }
            else level = start * (1.0f - envCurve (t, cR));
            break;
    }
    return level;
}

//==============================================================================
GranularEngine::GranularEngine()
{
    for (auto& p : playhead) p.store (0.25f);
    for (auto& o : scanOffsetShared) o.store (0.0);
    for (auto& h : playheadHeld) h.store (false);
    windowTables();
}

void GranularEngine::attach (juce::AudioProcessorValueTreeState& state)
{
    auto raw = [&state] (const juce::String& id)
    {
        auto* p = state.getRawParameterValue (id);
        jassert (p != nullptr);
        return p;
    };
    params.playMode = raw (ids::playMode);  params.voices = raw (ids::voices);  params.glide = raw (ids::glide);
    params.envA = raw (ids::envAttack);  params.envH = raw (ids::envHold);  params.envD = raw (ids::envDecay);
    params.envS = raw (ids::envSustain); params.envR = raw (ids::envRelease);
    params.curveA = raw (ids::envCurveA); params.curveD = raw (ids::envCurveD); params.curveR = raw (ids::envCurveR);
    params.scaleRoot = raw (ids::scaleRoot); params.scaleType = raw (ids::scaleType); params.scaleMask = raw (ids::scaleMask);
    for (int i = 0; i < numLanes; ++i)
    {
        auto& l = params.lanes[(size_t) i];
        auto r = [&] (const char* s) { return raw (ids::lane (i, s)); };
        l.tuneSt = r (ids::tuneSt); l.tuneCt = r (ids::tuneCt); l.key = r (ids::key); l.volume = r (ids::volume);
        l.pan = r (ids::pan); l.mute = r (ids::mute); l.solo = r (ids::solo); l.position = r (ids::position);
        l.scan = r (ids::scan); l.spray = r (ids::spray); l.size = r (ids::size); l.density = r (ids::density);
        l.cloud = r (ids::cloud); l.window = r (ids::window); l.shape = r (ids::shape); l.pitch = r (ids::pitch);
        l.random = r (ids::random); l.quant = r (ids::quant); l.octave = r (ids::octave); l.reverse = r (ids::reverse);
        l.spread = r (ids::spread); l.freeze = r (ids::freeze);
    }
    isAttached = true;
}

GranularEngine::Settings GranularEngine::readSettings() const noexcept
{
    if (! isAttached)
        return manual;

    Settings s;
    s.mode = (PlayMode) juce::jlimit (0, 2, (int) load (params.playMode, 0));
    s.voices = juce::jlimit (1, maxVoices, (int) load (params.voices, 8));
    s.glideMs = load (params.glide, 0);
    s.env.attackMs = load (params.envA, 20);  s.env.holdMs = load (params.envH, 0);
    s.env.decayMs = load (params.envD, 450);  s.env.sustain = load (params.envS, 70) * 0.01f;
    s.env.releaseMs = load (params.envR, 1200);
    s.env.curveA = load (params.curveA, 0);   s.env.curveD = load (params.curveD, 0);  s.env.curveR = load (params.curveR, 0);
    s.scaleRoot = (int) load (params.scaleRoot, 0);
    s.scaleMask = effectiveScaleMask ((int) load (params.scaleType, 0), (int) load (params.scaleMask, 0xfff));
    for (int i = 0; i < numLanes; ++i)
    {
        const auto& p = params.lanes[(size_t) i];
        auto& l = s.lanes[(size_t) i];
        l.tuneSt = (int) load (p.tuneSt, 0);  l.tuneCt = (int) load (p.tuneCt, 0);
        l.key = load (p.key, 1) > 0.5f;       l.volumeDb = load (p.volume, -3);
        l.pan = load (p.pan, 0);              l.mute = load (p.mute, 0) > 0.5f;   l.solo = load (p.solo, 0) > 0.5f;
        l.position = load (p.position, 25) * 0.01f;  l.scan = load (p.scan, 0);  l.spray = load (p.spray, 10) * 0.01f;
        l.sizeMs = load (p.size, 120);        l.density = load (p.density, 15);  l.cloud = load (p.cloud, 1) > 0.5f;
        l.window = (int) load (p.window, 0);  l.shape = load (p.shape, 50) * 0.01f;  l.pitch = (int) load (p.pitch, 0);
        l.randomCt = load (p.random, 0);      l.quant = load (p.quant, 0) > 0.5f;   l.octave = load (p.octave, 0);
        l.reverse = load (p.reverse, 0) * 0.01f;  l.spread = load (p.spread, 40) * 0.01f;  l.freeze = load (p.freeze, 0) > 0.5f;
    }
    return s;
}

void GranularEngine::prepare (double fs, int maximumBlockSize)
{
    sampleRate = fs;
    maxBlock = juce::jmax (1, maximumBlockSize);
    for (int i = 0; i < numLanes; ++i)
    {
        laneRamp[(size_t) i].assign ((size_t) maxBlock, 0.0f);
        laneGain[(size_t) i].reset (fs, 0.02);
    }
    voiceL.assign ((size_t) maxBlock, 0.0f);
    voiceR.assign ((size_t) maxBlock, 0.0f);
    reset();
}

void GranularEngine::reset()
{
    for (auto& v : voices)
    {
        v.env.kill();
        for (auto& c : v.clouds) c.clear();
        v.note = -1;
        v.sustained = false;
    }
    fixed.env.kill();
    for (auto& c : fixed.clouds) c.clear();
    fixedHeld = 0;
    stackSize = 0;
    keyDown.fill (false);
    sustainPedal = false;
    scanOffset.fill (0.0);
    for (int i = 0; i < numLanes; ++i)
        laneGain[(size_t) i].setCurrentAndTargetValue (0.0f);
    activeVoices = 0;
}

float GranularEngine::nextRandom() noexcept
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return (float) (rng >> 8) * (1.0f / 16777216.0f);
}

int GranularEngine::popGrainEvents (GrainEvent* dest, int maxEvents) noexcept
{
    const auto scope = eventFifo.read (juce::jmin (maxEvents, eventFifo.getNumReady()));
    int n = 0;
    for (int i = 0; i < scope.blockSize1; ++i) dest[n++] = events[(size_t) (scope.startIndex1 + i)];
    for (int i = 0; i < scope.blockSize2; ++i) dest[n++] = events[(size_t) (scope.startIndex2 + i)];
    return n;
}

//==============================================================================
// Notes

bool GranularEngine::anythingSounding() const noexcept
{
    if (fixed.env.isActive())
        return true;
    for (int i = 0; i < cur.voices; ++i)
        if (voices[(size_t) i].env.isActive())
            return true;
    return false;
}

void GranularEngine::startVoice (Voice& v, int note, float velocity) noexcept
{
    v.note = note;
    v.velocity = velocity;
    v.targetNote = (float) note;
    v.sustained = false;
    v.age = ++voiceCounter;
    v.env.noteOn();
}

void GranularEngine::noteOn (int note, float velocity) noexcept
{
    // Nouvelle phrase (rien ne sonne) : le Scan repart de la Position
    if (! anythingSounding())
        for (int i = 0; i < numLanes; ++i)
            if (! cur.lanes[(size_t) i].freeze)
                scanOffset[(size_t) i] = 0.0;

    keyDown[(size_t) note] = true;

    // Nuage partage des lanes a hauteur fixe
    if (fixedHeld++ == 0)
    {
        fixed.velocity = velocity;
        fixed.env.noteOn();
    }

    if (cur.mode == PlayMode::poly)
    {
        Voice* target = nullptr;
        for (int i = 0; i < cur.voices && target == nullptr; ++i)   // meme note deja jouee : on la reprend
            if (voices[(size_t) i].note == note && voices[(size_t) i].env.isActive())
                target = &voices[(size_t) i];
        for (int i = 0; i < cur.voices && target == nullptr; ++i)
            if (! voices[(size_t) i].env.isActive())
                target = &voices[(size_t) i];
        if (target == nullptr)   // vol de voix : la plus ancienne en release, sinon la plus ancienne
        {
            for (int pass = 0; pass < 2 && target == nullptr; ++pass)
            {
                juce::uint32 oldest = 0xffffffffu;
                for (int i = 0; i < cur.voices; ++i)
                {
                    auto& v = voices[(size_t) i];
                    if ((pass == 1 || v.env.isReleasing()) && v.age < oldest) { oldest = v.age; target = &v; }
                }
            }
        }
        startVoice (*target, note, velocity);
        target->currentNote = (float) note;
        return;
    }

    // Mono / Legato : une voix, pile des notes tenues
    for (int i = 0; i < stackSize; ++i)
        if (noteStack[(size_t) i] == note)
        {
            std::copy (noteStack.begin() + i + 1, noteStack.begin() + stackSize, noteStack.begin() + i);
            --stackSize;
            break;
        }
    if (stackSize < (int) noteStack.size())
        noteStack[(size_t) stackSize++] = (juce::uint8) note;

    auto& v = voices[0];
    const bool wasActive = v.env.isActive() && ! v.env.isReleasing();
    v.note = note;
    v.targetNote = (float) note;
    v.velocity = velocity;
    v.sustained = false;
    if (cur.glideMs <= 0.0f || ! v.env.isActive())
        v.currentNote = (float) note;
    if (cur.mode == PlayMode::mono || ! wasActive)
        v.env.noteOn();
}

void GranularEngine::noteOff (int note) noexcept
{
    keyDown[(size_t) note] = false;
    if (fixedHeld > 0 && --fixedHeld == 0 && ! sustainPedal)
        fixed.env.noteOff();

    if (cur.mode == PlayMode::poly)
    {
        for (int i = 0; i < maxVoices; ++i)
        {
            auto& v = voices[(size_t) i];
            if (v.note == note && v.env.isActive() && ! v.env.isReleasing())
            {
                if (sustainPedal) v.sustained = true;
                else v.env.noteOff();
            }
        }
        return;
    }

    for (int i = 0; i < stackSize; ++i)
        if (noteStack[(size_t) i] == note)
        {
            std::copy (noteStack.begin() + i + 1, noteStack.begin() + stackSize, noteStack.begin() + i);
            --stackSize;
            break;
        }

    auto& v = voices[0];
    if (stackSize > 0)
    {
        const int back = noteStack[(size_t) stackSize - 1];
        v.note = back;
        v.targetNote = (float) back;
        if (cur.glideMs <= 0.0f)
            v.currentNote = (float) back;
    }
    else if (sustainPedal)
        v.sustained = true;
    else
        v.env.noteOff();
}

void GranularEngine::releaseSustained() noexcept
{
    for (auto& v : voices)
        if (v.sustained)
        {
            v.sustained = false;
            if (! keyDown[(size_t) juce::jlimit (0, 127, v.note)])
                v.env.noteOff();
        }
    if (fixedHeld == 0)
        fixed.env.noteOff();
}

void GranularEngine::handleMidi (const juce::MidiMessage& m) noexcept
{
    if (m.isNoteOn())
        noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber());
    else if (m.isSustainPedalOn())
        sustainPedal = true;
    else if (m.isSustainPedalOff())
    {
        sustainPedal = false;
        releaseSustained();
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        for (auto& v : voices) { v.sustained = false; v.env.noteOff(); }
        fixed.env.noteOff();
        fixedHeld = 0;
        stackSize = 0;
        keyDown.fill (false);
        if (m.isAllSoundOff())
            reset();
    }
}

//==============================================================================
// Grains

void GranularEngine::spawnGrain (Cloud& c, int lane, const SampleData& s, float noteValue, float velGain, int offset) noexcept
{
    const auto& L = cur.lanes[(size_t) lane];

    Grain* g = nullptr;
    for (auto& candidate : c.grains)
        if (! candidate.active) { g = &candidate; break; }
    if (g == nullptr)
        return;   // nuage plein : on saute ce grain

    // Hauteur : note jouee (ou 60) + Pitch + alea (quantifie ou non) + octave + accord du sample
    float musical = noteValue + (float) L.pitch + (nextRandom() * 2.0f - 1.0f) * L.randomCt * 0.01f;
    if (L.quant)
        musical = quantizeToScale (musical, cur.scaleRoot, cur.scaleMask);
    int oct = 0;
    const float octP = octaveProbability (L.octave);
    if (octP > 0.0f && nextRandom() < octP)
        oct = L.octave < 0.0f ? -1 : 1;
    const float semis = (musical - 60.0f) + 12.0f * (float) oct + (float) L.tuneSt + (float) L.tuneCt * 0.01f;

    const bool rev = nextRandom() < L.reverse;
    const double ratio = std::exp2 ((double) semis / 12.0) * s.sampleRate / sampleRate;

    const int frames = s.numFrames();
    const double startNorm = wrap01 ((double) headNow[(size_t) lane] + (nextRandom() - 0.5f) * L.spray);

    const float sizeSec = L.sizeMs * 0.001f;
    g->len = juce::jmax (8, (int) (sizeSec * (float) sampleRate));
    g->invLen = 1.0f / (float) g->len;
    g->pos = startNorm * (frames - 1);
    g->inc = rev ? -ratio : ratio;
    g->age = 0;
    g->startOffset = offset;
    g->window = L.window;
    g->shape = L.shape;

    // Niveau : les grains qui se recouvrent s'additionnent, on compense
    const float overlap = juce::jmax (1.0f, L.density * sizeSec);
    const float amp = velGain / std::sqrt (overlap);

    float pan = juce::jlimit (-1.0f, 1.0f, L.pan + L.spread * (nextRandom() * 2.0f - 1.0f));
    if (s.audio.getNumChannels() > 1)
    {
        g->gainL = amp * juce::jmin (1.0f, 1.0f - pan);
        g->gainR = amp * juce::jmin (1.0f, 1.0f + pan);
    }
    else
    {
        const float a = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        g->gainL = amp * std::cos (a) * juce::MathConstants<float>::sqrt2;
        g->gainR = amp * std::sin (a) * juce::MathConstants<float>::sqrt2;
    }
    g->active = true;

    // Affichage (abandonne si l'interface ne lit pas)
    const auto scope = eventFifo.write (eventFifo.getFreeSpace() > 0 ? 1 : 0);
    if (scope.blockSize1 > 0)
    {
        auto& e = events[(size_t) scope.startIndex1];
        e.position = (float) startNorm;
        e.duration = sizeSec;
        e.speed = (float) (g->inc * sampleRate / juce::jmax (1, frames));
        e.amp = juce::jmin (1.0f, velGain * 1.2f);
        e.pan = pan;
        e.lane = (juce::int8) lane;
        e.octave = (juce::int8) oct;
    }
}

void GranularEngine::renderCloud (Cloud& c, int lane, float noteValue, float velGain, bool spawn, int start, int n) noexcept
{
    const SampleData* s = blockSample[(size_t) lane];
    if (s == nullptr || s->numFrames() < 4)
    {
        c.clear();
        return;
    }
    const auto& L = cur.lanes[(size_t) lane];

    // 1. Naissances dans ce segment
    if (spawn)
    {
        const double mean = sampleRate / (double) juce::jmax (0.5f, L.density);
        double cd = c.countdown;
        while (cd < (double) n)
        {
            spawnGrain (c, lane, *s, noteValue, velGain, juce::jmax (0, (int) cd));
            // Nuage : intervalles aleatoires (Poisson) ; Synchrone : reguliers
            const double step = L.cloud ? -std::log (juce::jmax (1.0e-4f, nextRandom())) * mean : mean;
            cd += juce::jmax (1.0, step);
        }
        c.countdown = cd - (double) n;
    }
    else
        c.countdown = 0.0;

    // 2. Rendu des grains actifs
    const int frames = s->numFrames();
    const float* srcL = s->audio.getReadPointer (0);
    const float* srcR = s->audio.getNumChannels() > 1 ? s->audio.getReadPointer (1) : srcL;
    const float* ramp = laneRamp[(size_t) lane].data() + start;
    float* outL = voiceL.data() + start;
    float* outR = voiceR.data() + start;

    for (auto& g : c.grains)
    {
        if (! g.active)
            continue;
        int i = g.startOffset;
        g.startOffset = 0;
        for (; i < n && g.age < g.len; ++i, ++g.age)
        {
            const float w = windowValue (g.window, (float) g.age * g.invLen, g.shape) * ramp[i];
            const float l = readHermite (srcL, frames, g.pos);
            const float r = srcR == srcL ? l : readHermite (srcR, frames, g.pos);
            outL[i] += l * w * g.gainL;
            outR[i] += r * w * g.gainR;
            g.pos += g.inc;
        }
        if (g.age >= g.len)
            g.active = false;
    }
}

void GranularEngine::renderSegment (float* outL, float* outR, int start, int n) noexcept
{
    if (n <= 0)
        return;

    const float glideCoef = cur.glideMs > 0.0f
        ? std::exp (-(float) n / (float) (cur.glideMs * 0.001 * sampleRate)) : 0.0f;

    auto renderVoiceLike = [&] (Env& env, std::array<Cloud, numLanes>& clouds, float noteValue, float velocity, bool keyLanes)
    {
        std::fill (voiceL.begin() + start, voiceL.begin() + start + n, 0.0f);
        std::fill (voiceR.begin() + start, voiceR.begin() + start + n, 0.0f);
        const float velGain = 0.25f + 0.75f * velocity;
        for (int l = 0; l < numLanes; ++l)
        {
            const bool mine = cur.lanes[(size_t) l].key == keyLanes;
            renderCloud (clouds[(size_t) l], l, keyLanes ? noteValue : 60.0f, velGain, mine && env.isActive(), start, n);
        }
        for (int i = 0; i < n; ++i)
        {
            const float e = env.next();
            outL[start + i] += voiceL[(size_t) (start + i)] * e;
            outR[start + i] += voiceR[(size_t) (start + i)] * e;
        }
    };

    for (int vi = 0; vi < maxVoices; ++vi)
    {
        auto& v = voices[(size_t) vi];
        if (vi >= cur.voices && v.env.isActive() && ! v.env.isReleasing())
            v.env.noteOff();   // moins de voix qu'avant : on relache celles en trop
        if (! v.env.isActive())
        {
            for (auto& c : v.clouds) c.clear();
            continue;
        }
        v.currentNote = v.targetNote + (v.currentNote - v.targetNote) * glideCoef;
        renderVoiceLike (v.env, v.clouds, v.currentNote, v.velocity, true);
    }

    if (fixed.env.isActive())
        renderVoiceLike (fixed.env, fixed.clouds, 60.0f, fixed.velocity, false);
    else
        for (auto& c : fixed.clouds) c.clear();
}

//==============================================================================
void GranularEngine::process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi) noexcept
{
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    if (buffer.getNumChannels() < 2 || numSamples == 0)
        return;

    cur = readSettings();
    for (auto& v : voices) v.env.configure (cur.env, sampleRate);
    fixed.env.configure (cur.env, sampleRate);
    tailSeconds = cur.env.releaseMs * 0.001 + 2.0;

    for (int l = 0; l < numLanes; ++l)
        blockSample[(size_t) l] = bank.get (l);

    // Tetes de lecture : Position + defilement du Scan (seulement quand ca sonne)
    const bool sounding = anythingSounding() || ! midi.isEmpty();
    const double blockSec = numSamples / sampleRate;
    for (int l = 0; l < numLanes; ++l)
    {
        const auto& L = cur.lanes[(size_t) l];
        const auto* s = blockSample[(size_t) l];
        if (s != nullptr && sounding && ! L.freeze && ! playheadHeld[(size_t) l].load()
            && s->lengthSeconds() > 0.0)
            scanOffset[(size_t) l] = wrap01 (scanOffset[(size_t) l] + scanSpeed (L.scan) * blockSec / s->lengthSeconds());
        headNow[(size_t) l] = (float) wrap01 ((double) L.position + scanOffset[(size_t) l]);
        playhead[(size_t) l].store (headNow[(size_t) l], std::memory_order_relaxed);
        scanOffsetShared[(size_t) l].store (scanOffset[(size_t) l], std::memory_order_relaxed);
    }

    // Gain de chaque lane (volume, mute, solo), cible du lissage
    bool anySolo = false;
    for (auto& L : cur.lanes) anySolo |= L.solo;
    for (int l = 0; l < numLanes; ++l)
    {
        const auto& L = cur.lanes[(size_t) l];
        const bool audible = ! L.mute && (! anySolo || L.solo);
        laneGain[(size_t) l].setTargetValue (audible ? juce::Decibels::decibelsToGain (L.volumeDb, -59.9f) : 0.0f);
    }

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);

    // Morceaux d'au plus maxBlock echantillons, coupes aux evenements MIDI
    auto it = midi.cbegin();
    for (int chunk = 0; chunk < numSamples;)
    {
        const int len = juce::jmin (maxBlock, numSamples - chunk);
        for (int l = 0; l < numLanes; ++l)
        {
            auto& r = laneRamp[(size_t) l];
            for (int i = 0; i < len; ++i)
                r[(size_t) i] = laneGain[(size_t) l].getNextValue();
        }
        int pos = 0;
        while (it != midi.cend() && (*it).samplePosition < chunk + len)
        {
            const int ev = juce::jlimit (0, len, (*it).samplePosition - chunk);
            renderSegment (outL + chunk, outR + chunk, pos, ev - pos);
            pos = ev;
            handleMidi ((*it).getMessage());
            ++it;
        }
        renderSegment (outL + chunk, outR + chunk, pos, len - pos);
        chunk += len;
    }
    for (; it != midi.cend(); ++it)   // evenements hors du bloc (hote fantaisiste)
        handleMidi ((*it).getMessage());

    int active = 0;
    for (int i = 0; i < maxVoices; ++i)
        active += voices[(size_t) i].env.isActive() ? 1 : 0;
    activeVoices.store (active, std::memory_order_relaxed);
}

} // namespace ccb::granular
