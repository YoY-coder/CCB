#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"

namespace ccb
{

/** Potard CCB relie a un parametre.
    Libelle sous le potard ; au survol ou pendant le reglage, la valeur
    s'affiche a sa place, en neon. Double-clic = valeur par defaut.
    Peut aussi etre un curseur horizontal (Style::linear). */
class CCBKnob : public juce::Component
{
public:
    enum class Style { rotary, linear };

    CCBKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
             const juce::String& label, const juce::String& tooltip,
             juce::Colour accent = colours::cyan, bool bipolar = false, Style style = Style::rotary);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    /** Grise : le potard reste visible (sa valeur est conservee) mais s'eteint. */
    void enablementChanged() override { setAlpha (isEnabled() ? 1.0f : 0.32f); repaint(); }

    juce::Slider slider;

private:
    juce::String valueText() const;

    juce::RangedAudioParameter* param = nullptr;
    juce::String label;
    juce::Colour accent;
    Style style;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBKnob)
};

/** Bouton marche / arret relie a un parametre booleen. */
class CCBToggle : public juce::TextButton
{
public:
    CCBToggle (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
               const juce::String& buttonText, const juce::String& tooltip, juce::Colour accent = colours::cyan);

    void enablementChanged() override { setAlpha (isEnabled() ? 1.0f : 0.32f); juce::TextButton::enablementChanged(); }

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

/** Selecteur a segments relie a un parametre a choix (vitesse, suréchantillonnage...). */
class CCBChoice : public juce::Component
{
public:
    CCBChoice (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
               const juce::String& label, const juce::StringArray& segmentNames,
               const juce::String& tooltip, juce::Colour accent = colours::cyan);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void select (int index);

    juce::String label;
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBChoice)
};

} // namespace ccb
