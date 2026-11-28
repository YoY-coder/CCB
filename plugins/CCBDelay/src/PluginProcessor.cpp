#include "PluginProcessor.h"
#include "PluginEditor.h"

CCBDelayProcessor::CCBDelayProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CCBDelay", createLayout())
{
    delay.attach (state);
}

CCBDelayProcessor::~CCBDelayProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout CCBDelayProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    ccb::DelayProcessor::addParameters (layout);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { rndAmountID, 1 }, "RND Amount", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%").withAutomatable (false)));
    return layout;
}

bool CCBDelayProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Stereo uniquement, en entree comme en sortie.
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void CCBDelayProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    if (const auto bpm = ccb::DelayProcessor::tempoFrom (getPlayHead()))
        delay.setTempo (*bpm);
    delay.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

void CCBDelayProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    // Tempo de l'hote, lu a chaque bloc. Dans CCB Rack, c'est le processeur
    // parent qui le lira et le transmettra avec setTempo().
    const auto bpm = ccb::DelayProcessor::tempoFrom (getPlayHead());
    if (bpm.has_value())
        delay.setTempo (*bpm);
    hostTempo.store (bpm.has_value(), std::memory_order_relaxed);
    delay.process (buffer);
}

juce::AudioProcessorEditor* CCBDelayProcessor::createEditor()
{
    return new CCBDelayEditor (*this);
}

void CCBDelayProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("version_etat", stateVersion, nullptr);
    copy.setProperty ("uiWidth",  uiWidth.load(),  nullptr);
    copy.setProperty ("uiHeight", uiHeight.load(), nullptr);
    copy.setProperty ("drawerOpen", drawerOpen.load(), nullptr);
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void CCBDelayProcessor::setStateInformation (const void* data, int sizeInBytes)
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
            drawerOpen = (bool) tree.getProperty ("drawerOpen", false);
            state.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CCBDelayProcessor();
}
