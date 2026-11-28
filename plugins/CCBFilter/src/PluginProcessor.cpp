#include "PluginProcessor.h"
#include "PluginEditor.h"

CCBFilterProcessor::CCBFilterProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CCBFilter", createLayout())
{
    filter.attach (state);
    startTimerHz (10);
}

CCBFilterProcessor::~CCBFilterProcessor()
{
    stopTimer();
}

void CCBFilterProcessor::timerCallback()
{
    // La latence change quand on change de suréchantillonnage : on la
    // signale a l'hote depuis le fil principal, jamais depuis le fil audio.
    const int l = filter.getLatencySamples();
    if (l != getLatencySamples())
        setLatencySamples (l);
}

juce::AudioProcessorValueTreeState::ParameterLayout CCBFilterProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    ccb::FilterProcessor::addParameters (layout);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { rndAmountID, 1 }, "RND Amount", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%").withAutomatable (false)));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { analyzerID, 1 }, "Analyzer", true,
        juce::AudioParameterBoolAttributes().withAutomatable (false)));
    return layout;
}

bool CCBFilterProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Stereo uniquement, en entree comme en sortie.
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void CCBFilterProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    filter.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (filter.getLatencySamples());
}

void CCBFilterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    filter.process (buffer);
}

juce::AudioProcessorEditor* CCBFilterProcessor::createEditor()
{
    return new CCBFilterEditor (*this);
}

void CCBFilterProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("version_etat", stateVersion, nullptr);
    copy.setProperty ("uiWidth",  uiWidth.load(),  nullptr);
    copy.setProperty ("uiHeight", uiHeight.load(), nullptr);
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void CCBFilterProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CCBFilterProcessor();
}
