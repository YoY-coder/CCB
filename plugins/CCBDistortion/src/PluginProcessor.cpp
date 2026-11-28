#include "PluginProcessor.h"
#include "PluginEditor.h"

CCBDistortionProcessor::CCBDistortionProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CCBDistortion", createLayout())
{
    distortion.attach (state);
    startTimerHz (10);
}

CCBDistortionProcessor::~CCBDistortionProcessor()
{
    stopTimer();
}

void CCBDistortionProcessor::timerCallback()
{
    // La latence change quand on change de suréchantillonnage : on la
    // signale a l'hote depuis le fil principal, jamais depuis le fil audio.
    const int l = distortion.getLatencySamples();
    if (l != getLatencySamples())
        setLatencySamples (l);
}

juce::AudioProcessorValueTreeState::ParameterLayout CCBDistortionProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    ccb::DistortionProcessor::addParameters (layout);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { rndAmountID, 1 }, "RND Amount", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%").withAutomatable (false)));
    return layout;
}

bool CCBDistortionProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Stereo uniquement, en entree comme en sortie.
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void CCBDistortionProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    distortion.prepare (sampleRate, samplesPerBlock);
    scopeTap.prepare (sampleRate);
    setLatencySamples (distortion.getLatencySamples());
}

void CCBDistortionProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    distortion.process (buffer);
    scopeTap.push (buffer);   // affichage seulement
}

juce::AudioProcessorEditor* CCBDistortionProcessor::createEditor()
{
    return new CCBDistortionEditor (*this);
}

void CCBDistortionProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("version_etat", stateVersion, nullptr);
    copy.setProperty ("uiWidth",  uiWidth.load(),  nullptr);
    copy.setProperty ("uiHeight", uiHeight.load(), nullptr);
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void CCBDistortionProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CCBDistortionProcessor();
}
