#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/CompProcessor.h"

class CCBCompProcessor : public juce::AudioProcessor
{
public:
    CCBCompProcessor();
    ~CCBCompProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return state; }
    const ccb::CompProcessor& getComp() const noexcept { return comp; }

    /** Reglages propres au plugin (pas a la brique DSP), sauvegardes avec le projet. */
    static constexpr const char* rndAmountID   = "ccb_rndAmount";
    static constexpr const char* meterSourceID = "ccb_meterSource";   // GR / IN / OUT

    /** Taille de la fenetre, gardee dans l'etat du projet. */
    static constexpr int baseWidth = 1000, baseHeight = 660;   // = ccb::CCBModuleLayout
    std::atomic<int> uiWidth { baseWidth }, uiHeight { baseHeight };

    static constexpr int stateVersion = 1;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState state;
    ccb::CompProcessor comp;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBCompProcessor)
};
