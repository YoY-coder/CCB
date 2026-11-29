#include "PluginProcessor.h"
#include "PluginEditor.h"

CCBCompProcessor::CCBCompProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CCBComp", createLayout())
{
    comp.attach (state);
}

juce::AudioProcessorValueTreeState::ParameterLayout CCBCompProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    ccb::CompProcessor::addParameters (layout);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { rndAmountID, 1 }, "RND Amount", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%").withAutomatable (false)));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { meterSourceID, 1 }, "Meter", juce::StringArray { "GR", "IN", "OUT" }, 0,
        juce::AudioParameterChoiceAttributes().withAutomatable (false)));
    return layout;
}

bool CCBCompProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Stereo uniquement, en entree comme en sortie.
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void CCBCompProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    comp.prepare (sampleRate, samplesPerBlock);
    // Latence constante (suréchantillonnage de la couleur), annoncee a l'hote qui la compense.
    setLatencySamples (comp.getLatencySamples());
}

void CCBCompProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    comp.process (buffer);
}

juce::AudioProcessorEditor* CCBCompProcessor::createEditor()
{
    return new CCBCompEditor (*this);
}

void CCBCompProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("version_etat", stateVersion, nullptr);
    ccb::storeWindowSize (copy, uiWidth.load(), uiHeight.load());
    copy.setProperty ("drawerOpen", drawerOpen.load(), nullptr);
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void CCBCompProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Lecture tolerante : un etat illisible est ignore, jamais de plantage.
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            ccb::restoreWindowSize (tree, legacyBaseWidth, uiWidth, uiHeight);
            drawerOpen = (bool) tree.getProperty ("drawerOpen", false);
            state.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CCBCompProcessor();
}
