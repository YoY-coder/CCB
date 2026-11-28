#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "util/WindowSize.h"
#include "dsp/DelayProcessor.h"

/** CCB Delay : delay a bande / analogique vintage, graphique et simple.
    Toute la logique audio est dans ccb::DelayProcessor (shared/dsp/). */
class CCBDelayProcessor : public juce::AudioProcessor
{
public:
    CCBDelayProcessor();
    ~CCBDelayProcessor() override;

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
    /** Queue de l'effet : les repetitions continuent apres l'arret du son. */
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return state; }
    const ccb::DelayProcessor& getDelay() const noexcept { return delay; }

    /** Vrai si l'hote a fourni un tempo au dernier bloc (sinon 120 BPM par defaut). */
    bool hasHostTempo() const noexcept { return hostTempo.load (std::memory_order_relaxed); }

    /** Reglage "Amount" du bouton RND (propre au plugin, pas a la brique DSP). */
    static constexpr const char* rndAmountID = "ccb_rndAmount";

    /** Taille de la fenetre et etat du tiroir, gardes dans l'etat du projet. */
    static constexpr int baseWidth = ccb::uiBaseWidth, baseHeight = ccb::uiBaseHeight;
    /** Largeur de base d'avant la refonte : convertit la taille des anciens projets. */
    static constexpr int legacyBaseWidth = 1000;
    std::atomic<int> uiWidth { baseWidth }, uiHeight { baseHeight };
    std::atomic<bool> drawerOpen { false };

    /** Version du format d'etat sauvegarde (pour convertir les anciens projets). */
    static constexpr int stateVersion = 1;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState state;
    ccb::DelayProcessor delay;
    std::atomic<bool> hostTempo { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBDelayProcessor)
};
