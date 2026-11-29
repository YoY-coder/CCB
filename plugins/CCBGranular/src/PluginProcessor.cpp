#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace ccb::granular;

CCBGranularProcessor::CCBGranularProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CCBGranular", createLayout())
{
    engine.attach (state);
    filter.attach (state);
    masterParam = state.getRawParameterValue (ids::master);
    for (auto& l : loading) l.store (0);
    startTimerHz (4);
}

CCBGranularProcessor::~CCBGranularProcessor()
{
    stopTimer();
    loader.removeAllJobs (true, 5000);
}

juce::AudioProcessorValueTreeState::ParameterLayout CCBGranularProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addParameters (layout);
    ccb::FilterProcessor::addParameters (layout);
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { analyzerID, 1 }, "Analyzer", true,
        juce::AudioParameterBoolAttributes().withAutomatable (false)));
    return layout;
}

void CCBGranularProcessor::timerCallback()
{
    engine.getBank().collectGarbage();
    // Latence du filtre (suréchantillonnage) : signalee depuis le fil principal
    const int l = filter.getLatencySamples();
    if (l != getLatencySamples())
        setLatencySamples (l);
}

bool CCBGranularProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet().isDisabled();
}

void CCBGranularProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    filter.prepare (sampleRate, samplesPerBlock);
    masterGain.reset (sampleRate, 0.03);
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (masterParam->load(), -59.9f));
    setLatencySamples (filter.getLatencySamples());
}

void CCBGranularProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    engine.process (buffer, midi);
    filter.process (buffer);

    masterGain.setTargetValue (juce::Decibels::decibelsToGain (masterParam->load(), -59.9f));
    if (masterGain.isSmoothing())
        masterGain.applyGain (buffer, buffer.getNumSamples());
    else
        buffer.applyGain (masterGain.getTargetValue());
}

juce::AudioProcessorEditor* CCBGranularProcessor::createEditor()
{
    return new CCBGranularEditor (*this);
}

//==============================================================================
// Samples

void CCBGranularProcessor::loadSampleAsync (int lane, const juce::File& file)
{
    ++loading[(size_t) lane];
    loader.addJob ([this, lane, file]
    {
        juce::String error;
        auto s = loadSample (file, &error);
        if (s != nullptr)
            engine.getBank().set (lane, s);
        {
            const juce::ScopedLock sl (errorLock);
            loadErrors[(size_t) lane] = error;
        }
        --loading[(size_t) lane];
    });
}

void CCBGranularProcessor::clearSample (int lane)
{
    engine.getBank().set (lane, nullptr);
    const juce::ScopedLock sl (errorLock);
    loadErrors[(size_t) lane].clear();
}

juce::String CCBGranularProcessor::getLoadError (int lane) const
{
    const juce::ScopedLock sl (errorLock);
    return loadErrors[(size_t) lane];
}

//==============================================================================
// Etat : parametres + samples (chemin, et audio embarque en FLAC si assez court)

void CCBGranularProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("version_etat", stateVersion, nullptr);
    copy.setProperty ("uiWidth", uiWidth.load(), nullptr);

    juce::ValueTree samples ("SAMPLES");
    for (int i = 0; i < numLanes; ++i)
    {
        auto s = engine.getBank().getShared (i);
        if (s == nullptr)
            continue;
        juce::ValueTree t ("SAMPLE");
        t.setProperty ("lane", i, nullptr);
        t.setProperty ("name", s->name, nullptr);
        t.setProperty ("path", s->path, nullptr);
        juce::MemoryBlock flac;
        if (encodeEmbedded (*s, flac))
            t.setProperty ("flac", flac.toBase64Encoding(), nullptr);
        samples.addChild (t, -1, nullptr);
    }
    copy.removeChild (copy.getChildWithName ("SAMPLES"), nullptr);
    copy.addChild (samples, -1, nullptr);

    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void CCBGranularProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Lecture tolerante : un etat illisible est ignore, jamais de plantage.
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;

    auto tree = juce::ValueTree::fromXml (*xml);
    // version_etat 1 : format actuel.
    // Taille de fenetre : rapport fixe, de 50 % a 200 % de la base 1480 x 1000
    const int w = juce::jlimit (baseWidth / 2, baseWidth * 2, (int) tree.getProperty ("uiWidth", uiWidth.load()));
    uiWidth = w;
    uiHeight = juce::roundToInt (w * (double) baseHeight / baseWidth);

    const auto samples = tree.getChildWithName ("SAMPLES");
    tree.removeChild (samples, nullptr);
    state.replaceState (tree);

    std::array<bool, numLanes> found {};
    for (const auto& t : samples)
    {
        const int lane = (int) t.getProperty ("lane", -1);
        if (lane < 0 || lane >= numLanes)
            continue;
        const juce::String name = t.getProperty ("name"), path = t.getProperty ("path");
        SampleData::Ptr s;
        juce::MemoryBlock flac;
        if (t.hasProperty ("flac") && flac.fromBase64Encoding (t.getProperty ("flac").toString()))
            s = loadEmbedded (flac, name, path);
        if (s == nullptr && path.isNotEmpty() && juce::File (path).existsAsFile())
            s = loadSample (juce::File (path));
        engine.getBank().set (lane, s);
        found[(size_t) lane] = true;
        if (s == nullptr)
        {
            const juce::ScopedLock sl (errorLock);
            loadErrors[(size_t) lane] = "Sample introuvable : " + name;
        }
    }
    for (int i = 0; i < numLanes; ++i)
        if (! found[(size_t) i])
            engine.getBank().set (i, nullptr);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CCBGranularProcessor();
}
