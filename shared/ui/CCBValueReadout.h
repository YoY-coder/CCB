#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include <functional>

namespace ccb
{

/** Valeur cle affichee en grand texte neon (ex. "DRIVE  +18 dB").

    - clic : un champ s'ouvre pour taper la valeur au clavier (Entree valide,
      Echap annule) ;
    - double-clic : valeur par defaut ;
    - survol : la valeur est soulignee, une info-bulle rappelle l'usage.
    Reste a jour quand le parametre bouge (automation, autres controles). */
class CCBValueReadout : public juce::Component,
                        public juce::SettableTooltipClient,
                        private juce::TextEditor::Listener
{
public:
    CCBValueReadout (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                     const juce::String& label, juce::Colour accent, float valueHeight = 34.0f,
                     juce::Justification justification = juce::Justification::left);
    ~CCBValueReadout() override;

    /** Texte affiche a la place du texte du parametre (ex. ratio FET cranté). */
    std::function<juce::String()> textOverride;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void enablementChanged() override { setAlpha (isEnabled() ? 1.0f : 0.35f); }

    /** Ouvre le champ de saisie (public pour les tests). */
    void beginEditing();
    bool isEditing() const noexcept { return editor != nullptr && editor->isVisible(); }

    juce::String currentText() const;

    static void drawNeonText (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area,
                              juce::Font font, juce::Colour colour, juce::Justification j);

private:
    void textEditorReturnKeyPressed (juce::TextEditor&) override;
    void textEditorEscapeKeyPressed (juce::TextEditor&) override;
    void textEditorFocusLost (juce::TextEditor&) override;
    void commit();
    void cancel();

    juce::RangedAudioParameter* param = nullptr;
    juce::String label;
    juce::Colour accent;
    float valueHeight;
    juce::Justification justification;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    std::unique_ptr<juce::TextEditor> editor;
    bool committing = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBValueReadout)
};

} // namespace ccb
