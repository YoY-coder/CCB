#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

/** Etape 1 : interface provisoire generee par JUCE (une ligne par parametre).
    La vraie interface CCB arrive a l'etape 3. */
class CCBTapeEditor : public juce::GenericAudioProcessorEditor
{
public:
    explicit CCBTapeEditor (CCBTapeProcessor& p) : juce::GenericAudioProcessorEditor (p) {}
};
