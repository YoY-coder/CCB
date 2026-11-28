#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/DistortionProcessor.h"

class CCBDistortionProcessor : public juce::AudioProcessor,
                         private juce::Timer
{
public:
    CCBDistortionProcessor();
    ~CCBDistortionProcessor() override;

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
    ccb::DistortionProcessor& getDistortion() noexcept { return distortion; }

    /** Reglage "Amount" du bouton RND (propre au plugin, pas a la brique DSP). */
    static constexpr const char* rndAmountID = "ccb_rndAmount";

    /** Taille de la fenetre, gardee dans l'etat du projet. */
    static constexpr int baseWidth = 1000, baseHeight = 600;
    std::atomic<int> uiWidth { baseWidth }, uiHeight { baseHeight };

    /** Version du format d'etat sauvegarde (pour convertir les anciens projets). */
    static constexpr int stateVersion = 1;

private:
    void timerCallback() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState state;
    ccb::DistortionProcessor distortion;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBDistortionProcessor)
};
