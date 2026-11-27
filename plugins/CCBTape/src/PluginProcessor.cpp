#include "PluginProcessor.h"
#include "PluginEditor.h"

CCBTapeProcessor::CCBTapeProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CCBTape", createLayout())
{
    tape.attach (state);
    startTimerHz (10);
}

CCBTapeProcessor::~CCBTapeProcessor()
{
    stopTimer();
}

void CCBTapeProcessor::timerCallback()
{
    // La latence change quand on change de suréchantillonnage : on la
    // signale a l'hote depuis le fil principal, jamais depuis le fil audio.
    const int l = tape.getLatencySamples();
    if (l != getLatencySamples())
        setLatencySamples (l);
}

juce::AudioProcessorValueTreeState::ParameterLayout CCBTapeProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    ccb::TapeProcessor::addParameters (layout);
    return layout;
}

bool CCBTapeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Stereo uniquement, en entree comme en sortie.
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void CCBTapeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    tape.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (tape.getLatencySamples());
}

void CCBTapeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    tape.process (buffer);
}

juce::AudioProcessorEditor* CCBTapeProcessor::createEditor()
{
    return new CCBTapeEditor (*this);
}

void CCBTapeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("version_etat", stateVersion, nullptr);
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void CCBTapeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Lecture tolerante : un etat illisible est ignore, jamais de plantage.
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CCBTapeProcessor();
}
