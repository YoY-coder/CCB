#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "util/WindowSize.h"
#include "dsp/CrushProcessor.h"

/** CCB Crush : bitcrusher graphique et vivant.
    Toute la logique audio est dans ccb::CrushProcessor (shared/dsp/). */
class CCBCrushProcessor : public juce::AudioProcessor
{
public:
    CCBCrushProcessor();
    ~CCBCrushProcessor() override;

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
    ccb::CrushProcessor& getCrush() noexcept { return crush; }

    /** Reglage "Amount" du bouton RND (propre au plugin, pas a la brique DSP). */
    static constexpr const char* rndAmountID = "ccb_rndAmount";

    /** Taille de la fenetre et etat du tiroir, gardes dans l'etat du projet. */
    static constexpr int baseWidth = ccb::uiBaseWidth, baseHeight = ccb::uiBaseHeight;
    /** Largeur de base d'avant la refonte : convertit la taille des anciens projets. */
    static constexpr int legacyBaseWidth = 1040;
    std::atomic<int> uiWidth { baseWidth }, uiHeight { baseHeight };
    std::atomic<bool> drawerOpen { false };

    /** Version du format d'etat sauvegarde (pour convertir les anciens projets). */
    static constexpr int stateVersion = 1;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState state;
    ccb::CrushProcessor crush;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBCrushProcessor)
};
