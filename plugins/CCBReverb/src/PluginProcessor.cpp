#include "PluginProcessor.h"
#include "PluginEditor.h"

CCBReverbProcessor::CCBReverbProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CCBReverb", createLayout())
{
    reverb.attach (state);
}

CCBReverbProcessor::~CCBReverbProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout CCBReverbProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    ccb::ReverbProcessor::addParameters (layout);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { rndAmountID, 1 }, "RND Amount", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%").withAutomatable (false)));
    return layout;
}

bool CCBReverbProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Stereo uniquement, en entree comme en sortie.
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void CCBReverbProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Toutes les lignes a retard sont allouees ici, a leur taille maximale.
    if (const auto bpm = ccb::ReverbProcessor::tempoFrom (getPlayHead()))
        reverb.setTempo (*bpm);
    reverb.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

void CCBReverbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    // Tempo de l'hote, lu a chaque bloc (pre-delai synchronise). Dans CCB Rack, c'est
    // le processeur parent qui le lira et le transmettra avec setTempo().
    const auto bpm = ccb::ReverbProcessor::tempoFrom (getPlayHead());
    if (bpm.has_value())
        reverb.setTempo (*bpm);
    hostTempo.store (bpm.has_value(), std::memory_order_relaxed);
    reverb.process (buffer);
}

juce::AudioProcessorEditor* CCBReverbProcessor::createEditor()
{
    return new CCBReverbEditor (*this);
}

void CCBReverbProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("version_etat", stateVersion, nullptr);
    ccb::storeWindowSize (copy, uiWidth.load(), uiHeight.load());
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void CCBReverbProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Lecture tolerante : un etat illisible est ignore, jamais de plantage.
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            // version_etat 1 : format actuel. Les futurs formats seront convertis ici.
            ccb::restoreWindowSize (tree, legacyBaseWidth, uiWidth, uiHeight);
            state.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CCBReverbProcessor();
}
