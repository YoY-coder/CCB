#include "CCBComponents.h"

namespace ccb
{

//==============================================================================
CCBKnob::CCBKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                  const juce::String& labelText, const juce::String& tooltip,
                  juce::Colour accentColour, bool bipolar, Style s)
    : param (state.getParameter (paramID)), label (labelText), accent (accentColour), style (s)
{
    jassert (param != nullptr);

    slider.setSliderStyle (style == Style::rotary ? juce::Slider::RotaryHorizontalVerticalDrag
                                                  : juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    slider.setVelocityBasedMode (false);
    slider.setMouseDragSensitivity (220);
    slider.getProperties().set ("bipolar", bipolar);
    slider.setTooltip (tooltip);
    slider.addMouseListener (this, false);
    slider.onValueChange = [this] { repaint(); };
    slider.onDragStart   = [this] { repaint(); };
    slider.onDragEnd     = [this] { repaint(); };
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);

    // Double-clic : retour a la valeur par defaut du parametre
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

juce::String CCBKnob::valueText() const
{
    auto t = param->getCurrentValueAsText();
    const auto unit = param->getLabel();
    return unit.isEmpty() ? t : t + " " + unit;
}

void CCBKnob::paint (juce::Graphics& g)
{
    const bool showValue = slider.isMouseOverOrDragging();
    auto area = getLocalBounds().toFloat();
    auto text = style == Style::rotary ? area.removeFromBottom (20.0f) : area.removeFromTop (18.0f);

    if (showValue)
    {
        g.setColour (accent);
        g.setFont (CCBLookAndFeel::monoFont (16.0f));
        g.drawText (valueText(), text, style == Style::rotary ? juce::Justification::centred
                                                               : juce::Justification::centredLeft);
    }
    else
    {
        g.setColour (colours::dim);
        g.setFont (CCBLookAndFeel::titleFont (12.5f));
        g.drawText (CCBLookAndFeel::upper (label), text, style == Style::rotary ? juce::Justification::centred
                                                                      : juce::Justification::centredLeft);
    }
}

void CCBKnob::resized()
{
    auto area = getLocalBounds();
    if (style == Style::rotary)
    {
        area.removeFromBottom (20);
        const int size = juce::jmin (area.getWidth(), area.getHeight());
        slider.setBounds (area.withSizeKeepingCentre (size, size));
    }
    else
    {
        area.removeFromTop (18);
        slider.setBounds (area);
    }
}

//==============================================================================
CCBToggle::CCBToggle (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                      const juce::String& buttonText, const juce::String& tooltip, juce::Colour accent)
    : juce::TextButton (buttonText)
{
    setClickingTogglesState (true);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setTooltip (tooltip);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, paramID, *this);
}

//==============================================================================
CCBChoice::CCBChoice (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                      const juce::String& labelText, const juce::StringArray& names,
                      const juce::String& tooltip, juce::Colour accent)
    : label (labelText)
{
    auto* p = state.getParameter (paramID);
    jassert (p != nullptr);

    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (names[i]));
        b->setColour (juce::TextButton::buttonOnColourId, accent);
        b->setTooltip (tooltip);
        b->setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i < names.size() - 1 ? juce::Button::ConnectedOnRight : 0));
        b->onClick = [this, i] { if (attachment != nullptr) attachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }

    attachment = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v) { select (juce::roundToInt (v)); });
    attachment->sendInitialUpdate();
}

void CCBChoice::select (int index)
{
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == index, juce::dontSendNotification);
}

void CCBChoice::paint (juce::Graphics& g)
{
    g.setColour (colours::dim);
    g.setFont (CCBLookAndFeel::titleFont (12.5f));
    g.drawText (CCBLookAndFeel::upper (label), getLocalBounds().removeFromTop (18), juce::Justification::centredLeft);
}

void CCBChoice::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (20);
    const int w = area.getWidth() / juce::jmax (1, buttons.size());
    for (auto* b : buttons)
        b->setBounds (area.removeFromLeft (w).reduced (2, 0));
}

} // namespace ccb
