#include "PluginProcessor.h"
#include "PluginEditor.h"

CCBNoiseProcessor::CCBNoiseProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CCBNoise", createLayout())
{
    noise.attach (state);
}

CCBNoiseProcessor::~CCBNoiseProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout CCBNoiseProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    ccb::NoiseProcessor::addParameters (layout);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { rndAmountID, 1 }, "RND Amount", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%").withAutomatable (false)));
    return layout;
}

bool CCBNoiseProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Stereo uniquement, en entree comme en sortie.
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void CCBNoiseProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    noise.setTransport (ccb::NoiseProcessor::transportFrom (getPlayHead()));
    noise.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

void CCBNoiseProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    // Lecture / arret de l'hote : le bruit s'eteint en fondu a l'arret (si demande).
    // Dans CCB Rack, c'est le processeur parent qui fera cette lecture.
    const auto t = ccb::NoiseProcessor::transportFrom (getPlayHead());
    noise.setTransport (t);
    lastTransport.store (t, std::memory_order_relaxed);
    noise.process (buffer);
}

juce::AudioProcessorEditor* CCBNoiseProcessor::createEditor()
{
    return new CCBNoiseEditor (*this);
}

void CCBNoiseProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("version_etat", stateVersion, nullptr);
    copy.setProperty ("uiWidth",  uiWidth.load(),  nullptr);
    copy.setProperty ("uiHeight", uiHeight.load(), nullptr);
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void CCBNoiseProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Lecture tolerante : un etat illisible est ignore, jamais de plantage.
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            // version_etat 1 : format actuel. Les futurs formats seront convertis ici.
            const int w = tree.getProperty ("uiWidth", baseWidth);
            const int h = tree.getProperty ("uiHeight", baseHeight);
            uiWidth  = juce::jlimit (baseWidth / 2, baseWidth * 3, w);
            uiHeight = juce::jlimit (baseHeight / 2, baseHeight * 3, h);
            state.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CCBNoiseProcessor();
}
