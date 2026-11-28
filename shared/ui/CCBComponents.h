#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include <functional>

namespace ccb
{

/** Curseur JUCE avec reglage fin : Shift + glisser = 8x plus precis.
    Le passage en mode fin (et le retour) se fait sans saut de valeur. */
class CCBFineSlider : public juce::Slider
{
public:
    static constexpr float fineFactor = 0.125f;

    void mouseDown (const juce::MouseEvent& e) override
    {
        lastReal = virtualPos = e.position;
        juce::Slider::mouseDown (e);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const auto d = e.position - lastReal;
        lastReal = e.position;
        virtualPos += d * (e.mods.isShiftDown() ? fineFactor : 1.0f);
        juce::Slider::mouseDrag (e.withNewPosition (virtualPos));
    }

    void mouseUp (const juce::MouseEvent& e) override { juce::Slider::mouseUp (e.withNewPosition (virtualPos)); }

private:
    juce::Point<float> lastReal, virtualPos;
};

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

    CCBFineSlider slider;

    /** Mise en valeur (potard principal) : libelle dans la couleur d'accent. */
    void setHighlighted (bool h) { highlighted = h; repaint(); }

private:
    juce::String valueText() const;
    bool highlighted = false;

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

/** Selecteur compact pour un parametre a choix avec beaucoup de valeurs
    (type de bruit...). Fleches gauche / droite pour passer au suivant,
    clic sur le nom pour la liste complete, molette pour defiler. */
class CCBSelector : public juce::Component, public juce::SettableTooltipClient
{
public:
    CCBSelector (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                 const juce::String& label, const juce::String& tooltip, juce::Colour accent = colours::cyan);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    int getIndex() const noexcept { return index; }
    std::function<void (int)> onChange;

private:
    juce::Rectangle<float> boxArea() const;
    void step (int delta);
    void choose (int newIndex);

    juce::String label;
    juce::Colour accent;
    juce::StringArray names;
    int index = 0;
    std::unique_ptr<juce::ParameterAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBSelector)
};

} // namespace ccb
