#include "CCBValueReadout.h"

namespace ccb
{

CCBValueReadout::CCBValueReadout (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                                  const juce::String& labelText, juce::Colour accentColour, float vh,
                                  juce::Justification j)
    : param (state.getParameter (paramID)), label (labelText), accent (accentColour), valueHeight (vh), justification (j)
{
    jassert (param != nullptr);
    registerParam (*this, paramID);
    setTooltip (juce::String::fromUTF8 ("Clic : taper une valeur au clavier. Double-clic : valeur par défaut."));
    setMouseCursor (juce::MouseCursor::IBeamCursor);
    attachment = std::make_unique<juce::ParameterAttachment> (*param, [this] (float) { repaint(); });
    attachment->sendInitialUpdate();
}

CCBValueReadout::~CCBValueReadout()
{
    if (editor != nullptr)
        editor->removeListener (this);
}

juce::String CCBValueReadout::currentText() const
{
    if (textOverride)
        return textOverride();
    auto t = param->getCurrentValueAsText();
    const auto unit = param->getLabel();
    return unit.isEmpty() || t.endsWith (unit) ? t : t + " " + unit;
}

void CCBValueReadout::drawNeonText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                                    juce::Font font, juce::Colour colour, juce::Justification j)
{
    g.setFont (font);
    // Halo : quelques passes decalees et transparentes (leger, pas de flou couteux)
    g.setColour (colour.withAlpha (0.10f));
    for (auto d : { juce::Point<float> (-1.5f, 0.0f), juce::Point<float> (1.5f, 0.0f),
                    juce::Point<float> (0.0f, -1.5f), juce::Point<float> (0.0f, 1.5f) })
        g.drawText (text, area.translated (d.x, d.y), j, false);
    g.setColour (colour.withAlpha (0.22f));
    g.drawText (text, area.translated (0.0f, 0.6f), j, false);
    g.setColour (colour.interpolatedWith (juce::Colours::white, 0.18f));
    g.drawText (text, area, j, false);
}

void CCBValueReadout::paint (juce::Graphics& g)
{
    auto a = getLocalBounds().toFloat();
    const bool over = isMouseOver (true) && isEnabled();
    auto labelArea = a.removeFromTop (16.0f);
    g.setColour (over ? accent : colours::dim);
    g.setFont (CCBLookAndFeel::titleFont (12.5f));
    g.drawText (CCBLookAndFeel::upper (label), labelArea, justification, false);

    if (isEditing())
        return;

    const auto font = CCBLookAndFeel::monoFont (valueHeight);
    drawNeonText (g, currentText(), a, font, accent, justification);

    if (over)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (font, currentText(), 0.0f, 0.0f);
        const float w = juce::jmin (a.getWidth(), ga.getBoundingBox (0, -1, true).getWidth());
        float x = a.getX();
        if (justification.testFlags (juce::Justification::right))                x = a.getRight() - w;
        else if (justification.testFlags (juce::Justification::horizontallyCentred)) x = a.getCentreX() - w * 0.5f;
        const float y = a.getCentreY() + valueHeight * 0.45f;
        g.setColour (accent.withAlpha (0.6f));
        for (float xx = x; xx < x + w; xx += 6.0f)
            g.fillRect (xx, y, 3.0f, 1.0f);
    }
}

void CCBValueReadout::resized()
{
    if (editor != nullptr)
        editor->setBounds (getLocalBounds().withTrimmedTop (16).reduced (0, 2));
}

void CCBValueReadout::mouseUp (const juce::MouseEvent& e)
{
    if (! isEnabled() || e.mods.isPopupMenu() || e.getNumberOfClicks() > 1 || e.mouseWasDraggedSinceMouseDown())
        return;
    beginEditing();
}

void CCBValueReadout::mouseDoubleClick (const juce::MouseEvent&)
{
    if (! isEnabled()) return;
    cancel();
    attachment->setValueAsCompleteGesture (param->convertFrom0to1 (param->getDefaultValue()));
}

void CCBValueReadout::beginEditing()
{
    if (editor == nullptr)
    {
        editor = std::make_unique<juce::TextEditor>();
        editor->setFont (CCBLookAndFeel::monoFont (valueHeight * 0.7f));
        editor->setColour (juce::TextEditor::backgroundColourId, colours::panel);
        editor->setColour (juce::TextEditor::textColourId, accent);
        editor->setColour (juce::TextEditor::outlineColourId, accent.withAlpha (0.6f));
        editor->setColour (juce::TextEditor::focusedOutlineColourId, accent);
        editor->setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.3f));
        editor->setColour (juce::CaretComponent::caretColourId, accent);
        editor->setJustification (justification.getOnlyHorizontalFlags() | juce::Justification::verticallyCentred);
        editor->addListener (this);
        addChildComponent (*editor);
    }
    resized();
    // Valeur nue (sans unite) : on tape un nombre
    editor->setText (param->getCurrentValueAsText().upToFirstOccurrenceOf (" ", false, false), false);
    editor->setVisible (true);
    editor->selectAll();
    editor->grabKeyboardFocus();
    repaint();
}

void CCBValueReadout::commit()
{
    if (editor == nullptr || ! editor->isVisible() || committing) return;
    committing = true;
    const auto text = editor->getText().trim();
    editor->setVisible (false);
    if (text.isNotEmpty())
        attachment->setValueAsCompleteGesture (param->convertFrom0to1 (param->getValueForText (text)));
    committing = false;
    repaint();
}

void CCBValueReadout::cancel()
{
    if (editor != nullptr) editor->setVisible (false);
    repaint();
}

void CCBValueReadout::textEditorReturnKeyPressed (juce::TextEditor&) { commit(); }
void CCBValueReadout::textEditorEscapeKeyPressed (juce::TextEditor&) { cancel(); }
void CCBValueReadout::textEditorFocusLost (juce::TextEditor&) { commit(); }

} // namespace ccb
