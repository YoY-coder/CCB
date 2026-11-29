#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "util/WindowSize.h"
#include "dsp/FilterProcessor.h"

class CCBFilterProcessor : public juce::AudioProcessor,
                           private juce::Timer
{
public:
    CCBFilterProcessor();
    ~CCBFilterProcessor() override;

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
    double getTailLengthSeconds() const override { return 0.5; }   // resonance qui sonne encore

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return state; }
    ccb::FilterProcessor& getFilter() noexcept { return filter; }

    /** Reglages propres au plugin (pas a la brique DSP), non automatisables. */
    static constexpr const char* rndAmountID = "ccb_rndAmount";
    static constexpr const char* analyzerID  = "ccb_analyzer";

    /** Taille de la fenetre, gardee dans l'etat du projet. */
    static constexpr int baseWidth = ccb::uiBaseWidth, baseHeight = ccb::uiBaseHeight;
    /** Largeur de base d'avant la refonte : convertit la taille des anciens projets. */
    static constexpr int legacyBaseWidth = 1100;
    std::atomic<int> uiWidth { baseWidth }, uiHeight { baseHeight };
    /** Tiroir "..." ouvert (garde avec le projet, ferme par defaut). */
    std::atomic<bool> drawerOpen { false };

    static constexpr int stateVersion = 1;

private:
    void timerCallback() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState state;
    ccb::FilterProcessor filter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBFilterProcessor)
};
