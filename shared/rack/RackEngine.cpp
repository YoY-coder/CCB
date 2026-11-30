#include "RackEngine.h"

namespace ccb
{

using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
    const RackSlotInfo slotInfos[numRackSlots] = {
        { "filter",     "FILTER",     FilterProcessor::IDs::bypass,     true,  FilterProcessor::IDs::mix },
        { "distortion", "DISTORTION", DistortionProcessor::IDs::bypass, true,  DistortionProcessor::IDs::mix },
        { "tape",       "TAPE",       TapeProcessor::IDs::bypass,       true,  TapeProcessor::IDs::mix },
        { "comp",       "COMP",       CompProcessor::IDs::bypass,       true,  CompProcessor::IDs::mix },
        { "crush",      "CRUSH",      CrushProcessor::IDs::bypass,      true,  CrushProcessor::IDs::mix },
        { "noise",      "NOISE",      NoiseProcessor::IDs::bypass,      true,  NoiseProcessor::IDs::mix },
        { "delay",      "DELAY",      DelayProcessor::IDs::bypass,      true,  DelayProcessor::IDs::mix },
        { "reverb",     "REVERB",     ReverbProcessor::IDs::bypass,     true,  ReverbProcessor::IDs::mix },
        { "eq1",        "EQ 1",       "eq1_on",                         false, nullptr },
        { "eq2",        "EQ 2",       "eq2_on",                         false, nullptr },
        { "multiband",  "MULTIBAND",  MultibandProcessor::IDs::on,      false, nullptr },
    };

    constexpr int ringSize = 1 << 15;
    constexpr float smoothingSeconds = 0.03f;

    float peakOf (const juce::AudioBuffer<float>& b) noexcept
    {
        float p = 0.0f;
        for (int c = 0; c < b.getNumChannels(); ++c)
            p = std::max (p, b.getMagnitude (c, 0, b.getNumSamples()));
        return std::isfinite (p) ? p : 0.0f;
    }
}

const char* RackEngine::moduleAmountID (RackSlot s) noexcept
{
    switch (s)
    {
        case RackSlot::filter:     return "rack_amtFilter";
        case RackSlot::distortion: return "rack_amtDistortion";
        case RackSlot::tape:       return "rack_amtTape";
        case RackSlot::comp:       return "rack_amtComp";
        case RackSlot::crush:      return "rack_amtCrush";
        default:                   return nullptr;
    }
}

const RackSlotInfo& rackSlotInfo (RackSlot s) noexcept
{
    return slotInfos[juce::jlimit (0, numRackSlots - 1, (int) s)];
}

RackEngine::RackEngine() : requestedOrder (pack (defaultOrder()))
{
    activeOrder = requestedOrder.load();
}

//==============================================================================
void RackEngine::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    FilterProcessor::addParameters (layout);
    DistortionProcessor::addParameters (layout);
    TapeProcessor::addParameters (layout);
    CompProcessor::addParameters (layout);
    CrushProcessor::addParameters (layout);
    NoiseProcessor::addParameters (layout);
    DelayProcessor::addParameters (layout);
    ReverbProcessor::addParameters (layout);
    EqProcessor::addParameters (layout, "eq1_", "EQ1 ");
    EqProcessor::addParameters (layout, "eq2_", "EQ2 ");
    MultibandProcessor::addParameters (layout);
    XyProcessor::addParameters (layout);

    auto db  = AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; });
    auto pct = AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; });
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::input, 1 },  "Rack Input",  NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, db));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Rack Output", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, db));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::amount, 1 }, "Rack Amount", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct));
    for (int i = 0; i < numRackModules; ++i)
        if (auto* id = moduleAmountID ((RackSlot) i))
            layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String (rackSlotInfo ((RackSlot) i).name) + " Amount",
                                                               NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::tilt, 1 }, "Rack Tilt", NormalisableRange<float> (-6.0f, 6.0f, 0.01f), 0.0f,
                                                       AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (
                                                           [] (float v, int) { return std::abs (v) < 0.05f ? String ("0 dB") : (v > 0 ? "+" : "") + String (v, 1) + " dB"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::width, 1 }, "Rack Width", NormalisableRange<float> (0.0f, 200.0f, 0.1f), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::monoBass, 1 }, "Rack Mono Bass", NormalisableRange<float> (0.0f, 300.0f, 1.0f), 0.0f,
                                                       AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
                                                           [] (float v, int) { return v < 20.0f ? String ("OFF") : String (roundToInt (v)) + " Hz"; })));
    layout.add (std::make_unique<AudioParameterBool>  (ParameterID { IDs::bypass, 1 }, "Rack Bypass", false));
    layout.add (std::make_unique<AudioParameterBool>  (ParameterID { IDs::zeroLatency, 1 }, "Zero Latency", false,
                                                       AudioParameterBoolAttributes().withAutomatable (false)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::rndAmount, 1 }, "Rack RND Amount",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 40.0f, pct.withAutomatable (false)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::moduleRndAmount, 1 }, "Module RND Amount",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
                                                       AudioParameterFloatAttributes().withLabel ("%").withAutomatable (false)));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::compMeterSource, 1 }, "Comp Meter",
                                                        StringArray { "GR", "IN", "OUT" }, 0,
                                                        AudioParameterChoiceAttributes().withAutomatable (false)));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::filterAnalyzer, 1 }, "Filter Analyzer", true,
                                                      AudioParameterBoolAttributes().withAutomatable (false)));
}

void RackEngine::attach (APVTS& state)
{
    filter.attach (state);
    distortion.attach (state);
    tape.attach (state);
    comp.attach (state);
    crush.attach (state);
    noise.attach (state);
    delay.attach (state);
    reverb.attach (state);
    eq1.attach (state);
    eq2.attach (state);
    multiband.attach (state);
    xy.attach (state);
    pInput  = state.getRawParameterValue (IDs::input);
    pOutput = state.getRawParameterValue (IDs::output);
    pAmount = state.getRawParameterValue (IDs::amount);
    pTilt     = state.getRawParameterValue (IDs::tilt);
    pWidth    = state.getRawParameterValue (IDs::width);
    pMonoBass = state.getRawParameterValue (IDs::monoBass);
    for (int i = 0; i < numRackModules; ++i)
        if (auto* id = moduleAmountID ((RackSlot) i))
            pModuleAmount[(size_t) i] = state.getRawParameterValue (id);
    pBypass = state.getRawParameterValue (IDs::bypass);
    jassert (pInput && pOutput && pAmount && pBypass && pTilt && pWidth && pMonoBass);
}

void RackEngine::addModuleRandomRanges (RackSlot s, Randomizer& r)
{
    switch (s)
    {
        case RackSlot::filter:     FilterProcessor::addRandomRanges (r); break;
        case RackSlot::distortion: DistortionProcessor::addRandomRanges (r); break;
        case RackSlot::tape:       TapeProcessor::addRandomRanges (r); break;
        case RackSlot::comp:       CompProcessor::addRandomRanges (r); break;
        case RackSlot::crush:      CrushProcessor::addRandomRanges (r); break;
        case RackSlot::noise:      NoiseProcessor::addRandomRanges (r); break;
        case RackSlot::delay:      DelayProcessor::addRandomRanges (r); break;
        case RackSlot::reverb:     ReverbProcessor::addRandomRanges (r); break;
        case RackSlot::eq1: case RackSlot::eq2: case RackSlot::multiband: case RackSlot::count: break;
    }
}

//==============================================================================
RackOrder RackEngine::defaultOrder() noexcept
{
    using S = RackSlot;
    return { S::filter, S::eq1, S::distortion, S::tape, S::comp, S::crush, S::eq2,
             S::noise, S::delay, S::reverb, S::multiband };
}

uint64_t RackEngine::pack (const RackOrder& o) noexcept
{
    uint64_t v = 0;
    for (int i = 0; i < numRackSlots; ++i)
        v |= (uint64_t) ((int) o[(size_t) i] & 0xF) << (4 * i);
    return v;
}

RackOrder RackEngine::unpack (uint64_t v) noexcept
{
    RackOrder o {};
    for (int i = 0; i < numRackSlots; ++i)
        o[(size_t) i] = (RackSlot) ((v >> (4 * i)) & 0xF);
    return o;
}

bool RackEngine::isValidOrder (const RackOrder& o) noexcept
{
    bool seen[numRackSlots] {};
    for (auto s : o)
    {
        const int i = (int) s;
        if (i < 0 || i >= numRackSlots || seen[i]) return false;
        seen[i] = true;
    }
    return true;
}

void RackEngine::setOrder (const RackOrder& o) noexcept
{
    if (isValidOrder (o))
        requestedOrder.store (pack (o), std::memory_order_relaxed);
}

juce::String RackEngine::orderToString (const RackOrder& o)
{
    juce::StringArray keys;
    for (auto s : o) keys.add (rackSlotInfo (s).key);
    return keys.joinIntoString (",");
}

RackOrder RackEngine::orderFromString (const juce::String& text)
{
    std::vector<RackSlot> list;
    bool used[numRackSlots] {};
    for (const auto& k : juce::StringArray::fromTokens (text, ",", ""))
        for (int i = 0; i < numRackSlots; ++i)
            if (k.trim() == slotInfos[i].key && ! used[i])
            {
                used[i] = true;
                list.push_back ((RackSlot) i);
            }
    // Emplacements absents : ajoutes a leur place par defaut (apres leur predecesseur)
    for (auto s : defaultOrder())
        if (! used[(int) s])
        {
            list.push_back (s);
            used[(int) s] = true;
        }
    RackOrder o {};
    for (int i = 0; i < numRackSlots; ++i) o[(size_t) i] = list[(size_t) i];
    return o;
}

//==============================================================================
void RackEngine::prepare (double sampleRate, int maximumBlockSize)
{
    fs = sampleRate > 0.0 ? sampleRate : 48000.0;
    maxBlock = juce::jmax (1, maximumBlockSize);
    filter.prepare (fs, maxBlock);
    distortion.prepare (fs, maxBlock);
    tape.prepare (fs, maxBlock);
    comp.prepare (fs, maxBlock);
    crush.prepare (fs, maxBlock);
    noise.prepare (fs, maxBlock);
    delay.prepare (fs, maxBlock);
    reverb.prepare (fs, maxBlock);
    eq1.prepare (fs, maxBlock);
    eq2.prepare (fs, maxBlock);
    multiband.prepare (fs, maxBlock);
    xy.prepare (fs, maxBlock);

    dryBuf.setSize (2, maxBlock, false, false, true);
    for (auto& r : dryRing) r.assign ((size_t) ringSize, 0.0f);
    ringMask = ringSize - 1;
    for (auto* sm : { &inSm, &outSm, &bypassSm, &tiltSm, &widthSm })
        sm->reset (fs, smoothingSeconds);
    tiltCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 800.0f / (float) fs);
    reset();
}

void RackEngine::setZeroLatency (bool z) noexcept
{
    zeroLatency = z;
    filter.setZeroLatency (z);
    distortion.setZeroLatency (z);
    tape.setZeroLatency (z);
    comp.setZeroLatency (z);
}

void RackEngine::reset()
{
    for (auto& r : dryRing) std::fill (r.begin(), r.end(), 0.0f);
    ringWrite = 0;
    inSm.setCurrentAndTargetValue (pInput ? juce::Decibels::decibelsToGain (pInput->load()) : 1.0f);
    outSm.setCurrentAndTargetValue (pOutput ? juce::Decibels::decibelsToGain (pOutput->load()) : 1.0f);
    tiltSm.setCurrentAndTargetValue (pTilt ? pTilt->load() : 0.0f);
    widthSm.setCurrentAndTargetValue (pWidth ? pWidth->load() * 0.01f : 1.0f);
    tiltLp[0] = tiltLp[1] = 0.0f;
    monoHp.reset();
    monoHz = 0.0f;
    applyIntensities();
    bypassSm.setCurrentAndTargetValue (pBypass && pBypass->load() > 0.5f ? 1.0f : 0.0f);
    activeOrder = requestedOrder.load (std::memory_order_relaxed);
    fade = Fade::none;
    latency.store (computeLatency(), std::memory_order_relaxed);
}

int RackEngine::computeLatency() const noexcept
{
    return filter.getLatencySamples() + distortion.getLatencySamples() + tape.getLatencySamples()
         + comp.getLatencySamples() + crush.getLatencySamples() + noise.getLatencySamples()
         + delay.getLatencySamples() + reverb.getLatencySamples() + eq1.getLatencySamples()
         + eq2.getLatencySamples() + multiband.getLatencySamples() + xy.getLatencySamples();
}

void RackEngine::applyIntensities() noexcept
{
    // Amount general x Amount du module. Delay, Reverb, Noise et le pad XY ne suivent que
    // l'Amount general ; les utilitaires (EQ, Multiband) n'en dependent pas.
    const float g = pAmount ? juce::jlimit (0.0f, 1.0f, pAmount->load() * 0.01f) : 1.0f;
    auto amt = [this, g] (RackSlot s)
    {
        auto* p = pModuleAmount[(size_t) s];
        return g * (p != nullptr ? juce::jlimit (0.0f, 1.0f, p->load() * 0.01f) : 1.0f);
    };
    filter.setIntensity (amt (RackSlot::filter));
    distortion.setIntensity (amt (RackSlot::distortion));
    tape.setIntensity (amt (RackSlot::tape));
    comp.setIntensity (amt (RackSlot::comp));
    crush.setIntensity (amt (RackSlot::crush));
    noise.setIntensity (g);
    delay.setIntensity (g);
    reverb.setIntensity (g);
    xy.setIntensity (g);
}

void RackEngine::processOutputStage (juce::AudioBuffer<float>& b) noexcept
{
    const int n = b.getNumSamples();
    if (b.getNumChannels() < 2) return;
    float* L = b.getWritePointer (0);
    float* R = b.getWritePointer (1);

    // Grave en mono : passe-haut sur le cote (S) seulement, le centre (M) est intact
    const float wantedHz = pMonoBass ? pMonoBass->load() : 0.0f;
    const bool mono = wantedHz >= 20.0f;
    if (mono && std::abs (wantedHz - monoHz) > 0.5f)
    {
        monoHz = wantedHz;
        monoHp.setHighPass (fs, monoHz, 0.70710678);
    }
    if (! mono) monoHz = 0.0f;

    const bool tiltActive = std::abs (tiltSm.getCurrentValue()) > 0.001f || tiltSm.isSmoothing();
    for (int i = 0; i < n; ++i)
    {
        float l = L[i], r = R[i];
        // Tilt : separation complementaire a 800 Hz (somme exacte quand le tilt est a 0)
        const float t = tiltSm.getNextValue();
        if (tiltActive)
        {
            const float gl = juce::Decibels::decibelsToGain (-0.5f * t), gh = juce::Decibels::decibelsToGain (0.5f * t);
            tiltLp[0] += tiltCoef * (l - tiltLp[0]);
            tiltLp[1] += tiltCoef * (r - tiltLp[1]);
            l = tiltLp[0] * gl + (l - tiltLp[0]) * gh;
            r = tiltLp[1] * gl + (r - tiltLp[1]) * gh;
        }
        // Largeur et grave en mono
        const float w = widthSm.getNextValue();
        float m = 0.5f * (l + r), sd = 0.5f * (l - r);
        if (mono) sd = monoHp.process (sd, 0);
        sd *= w;
        L[i] = m + sd;
        R[i] = m - sd;
    }
    monoHp.sanitize();
    for (auto& v : tiltLp) if (! std::isfinite (v)) v = 0.0f;
}

void RackEngine::processSlot (RackSlot s, juce::AudioBuffer<float>& b) noexcept
{
    switch (s)
    {
        case RackSlot::filter:     filter.process (b); break;
        case RackSlot::distortion: distortion.process (b); distortionTap.push (b); break;
        case RackSlot::tape:       tape.process (b); tapeTap.push (b); break;
        case RackSlot::comp:       comp.process (b); break;
        case RackSlot::crush:      crush.process (b); break;
        case RackSlot::noise:      noise.process (b); break;
        case RackSlot::delay:      delay.process (b); break;
        case RackSlot::reverb:     reverb.process (b); break;
        case RackSlot::eq1:        eq1.process (b); eq1Tap.push (b); break;
        case RackSlot::eq2:        eq2.process (b); eq2Tap.push (b); break;
        case RackSlot::multiband:  multiband.process (b); break;
        case RackSlot::count:      break;
    }
}

void RackEngine::process (juce::AudioBuffer<float>& buffer, std::optional<double> bpm, NoiseProcessor::Transport transport) noexcept
{
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const int n = buffer.getNumSamples();
    if (numCh == 0 || n == 0)
        return;
    if (n > maxBlock)
    {
        // Bloc plus grand qu'annonce : on le traite en morceaux
        for (int pos = 0; pos < n; pos += maxBlock)
        {
            juce::AudioBuffer<float> view (buffer.getArrayOfWritePointers(), numCh, pos, juce::jmin (maxBlock, n - pos));
            process (view, bpm, transport);
        }
        return;
    }

    if (bpm.has_value())
    {
        delay.setTempo (*bpm);
        reverb.setTempo (*bpm);
    }
    hostTempo.store (bpm.has_value(), std::memory_order_relaxed);
    noise.setTransport (transport);

    inSm.setTargetValue (juce::Decibels::decibelsToGain (pInput ? pInput->load() : 0.0f));
    outSm.setTargetValue (juce::Decibels::decibelsToGain (pOutput ? pOutput->load() : 0.0f));
    tiltSm.setTargetValue (pTilt ? pTilt->load() : 0.0f);
    widthSm.setTargetValue (pWidth ? pWidth->load() * 0.01f : 1.0f);
    applyIntensities();
    bypassSm.setTargetValue (pBypass && pBypass->load() > 0.5f ? 1.0f : 0.0f);

    // Sec d'origine (pour Mix et Bypass)
    for (int c = 0; c < numCh; ++c)
        dryBuf.copyFrom (c, 0, buffer, c, 0, n);
    inLevel.store (peakOf (buffer), std::memory_order_relaxed);

    // Entree
    for (int i = 0; i < n; ++i)
    {
        const float g = inSm.getNextValue();
        for (int c = 0; c < numCh; ++c)
            buffer.getWritePointer (c)[i] *= g;
    }

    // Changement d'ordre demande : fondu de sortie sur ce bloc, bascule, fondu d'entree au suivant
    const uint64_t wanted = requestedOrder.load (std::memory_order_relaxed);
    if (fade == Fade::none && wanted != activeOrder)
        fade = Fade::out;

    const auto order = unpack (activeOrder);
    for (auto s : order)
    {
        juce::AudioBuffer<float> view (buffer.getArrayOfWritePointers(), numCh, n);
        processSlot (s, view);
        slotLevel[(size_t) s].store (peakOf (buffer), std::memory_order_relaxed);
    }
    xy.process (buffer);
    processOutputStage (buffer);

    if (fade == Fade::out)
    {
        buffer.applyGainRamp (0, n, 1.0f, 0.0f);
        activeOrder = wanted;
        fade = Fade::in;
    }
    else if (fade == Fade::in)
    {
        buffer.applyGainRamp (0, n, 0.0f, 1.0f);
        fade = Fade::none;
    }

    // Sec retarde de la latence totale de la chaine
    const int lat = juce::jlimit (0, ringSize - 1, computeLatency());
    latency.store (lat, std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        const int w = (ringWrite + i) & ringMask;
        const int r = (w - lat) & ringMask;
        float d[2];
        for (int c = 0; c < numCh; ++c)
        {
            dryRing[c][(size_t) w] = dryBuf.getSample (c, i);
            d[c] = dryRing[c][(size_t) r];
        }
        const float og = outSm.getNextValue(), bp = bypassSm.getNextValue();
        for (int c = 0; c < numCh; ++c)
        {
            float* p = buffer.getWritePointer (c);
            float y = p[i] * og;
            y = y * (1.0f - bp) + d[c] * bp;
            p[i] = std::isfinite (y) ? y : 0.0f;
        }
    }
    ringWrite = (ringWrite + n) & ringMask;
    outLevel.store (peakOf (buffer), std::memory_order_relaxed);
    outputTap.push (buffer);
}

} // namespace ccb
