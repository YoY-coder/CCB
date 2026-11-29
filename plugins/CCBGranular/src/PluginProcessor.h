#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/FilterProcessor.h"
#include "dsp/granular/GranularEngine.h"

/** CCB Granular : instrument granulaire a trois lanes de samples.
    Chaine : moteur de grains (voix + enveloppe) -> CCB Filter -> Master. */
class CCBGranularProcessor : public juce::AudioProcessor,
                             private juce::Timer
{
public:
    CCBGranularProcessor();
    ~CCBGranularProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return engine.getTailSeconds(); }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return state; }
    ccb::granular::GranularEngine& getEngine() noexcept { return engine; }
    ccb::FilterProcessor& getFilter() noexcept { return filter; }

    //==========================================================================
    // Samples (fil de l'interface)

    /** Charge un fichier dans une lane, en arriere-plan. */
    void loadSampleAsync (int lane, const juce::File& file);
    void clearSample (int lane);
    /** Dernier message d'erreur de chargement (vide si tout va bien). */
    juce::String getLoadError (int lane) const;
    bool isLoading (int lane) const noexcept { return loading[(size_t) lane].load() > 0; }

    /** Reglage propre au plugin (non automatisable). */
    static constexpr const char* analyzerID = "ccb_analyzer";

    /** Taille de la fenetre, gardee dans l'etat du projet. */
    static constexpr int baseWidth = 1480, baseHeight = 1000;
    std::atomic<int> uiWidth { 1110 }, uiHeight { 750 };   // 75 % par defaut

    static constexpr int stateVersion = 1;

private:
    void timerCallback() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState state;
    ccb::granular::GranularEngine engine;
    ccb::FilterProcessor filter;
    std::atomic<float>* masterParam = nullptr;
    juce::SmoothedValue<float> masterGain;

    juce::ThreadPool loader { 1 };
    std::array<std::atomic<int>, ccb::granular::numLanes> loading {};
    std::array<juce::String, ccb::granular::numLanes> loadErrors;
    mutable juce::CriticalSection errorLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBGranularProcessor)
};
