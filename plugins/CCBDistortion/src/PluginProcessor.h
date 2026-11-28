#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/DistortionProcessor.h"
#include "util/ScopeTap.h"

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
    /** Copie de la sortie pour l'ecran (lecture seule, sans effet sur le son). */
    const ccb::ScopeTap& getScopeTap() const noexcept { return scopeTap; }

    /** Reglage "Amount" du bouton RND (propre au plugin, pas a la brique DSP). */
    static constexpr const char* rndAmountID = "ccb_rndAmount";

    /** Taille de la fenetre, gardee dans l'etat du projet. */
    static constexpr int baseWidth = 1000, baseHeight = 660;   // = ccb::CCBModuleLayout
    std::atomic<int> uiWidth { baseWidth }, uiHeight { baseHeight };

    /** Version du format d'etat sauvegarde (pour convertir les anciens projets). */
    static constexpr int stateVersion = 1;

private:
    void timerCallback() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState state;
    ccb::DistortionProcessor distortion;
    ccb::ScopeTap scopeTap;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBDistortionProcessor)
};
