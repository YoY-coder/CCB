#include "GranularWidgets.h"
#include "dsp/granular/GranularParams.h"

namespace ccbgran
{

using namespace ccb;

void setParam (juce::RangedAudioParameter* p, float realValue)
{
    if (p == nullptr)
        return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (realValue));
    p->endChangeGesture();
}

namespace
{
    juce::String paramText (juce::RangedAudioParameter* p)
    {
        auto t = p->getCurrentValueAsText();
        const auto unit = p->getLabel();
        return unit.isEmpty() ? t : t + " " + unit;
    }
}

//==============================================================================
ParamKnob::ParamKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& l,
                      const juce::String& tooltip, juce::Colour a, bool bipolar)
    : param (state.getParameter (paramID)), label (l), accent (a)
{
    jassert (param != nullptr);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    slider.setMouseDragSensitivity (CCBFineSlider::normalSensitivity);
    slider.getProperties().set ("bipolar", bipolar);
    slider.setTooltip (tooltip);
    slider.onValueChange = [this] { repaint(); };
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void ParamKnob::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const bool active = slider.isMouseOverOrDragging();
    g.setFont (CCBLookAndFeel::monoFont (13.5f));
    g.setColour (active ? accent : colours::text);
    const auto custom = textOverride ? textOverride() : juce::String();
    g.drawFittedText (custom.isNotEmpty() ? custom : paramText (param), area.removeFromBottom (34.0f).removeFromTop (17.0f).toNearestInt(),
                      juce::Justification::centred, 1, 0.75f);
    g.setFont (CCBLookAndFeel::titleFont (11.5f));
    g.setColour (colours::dim);
    g.drawText (CCBLookAndFeel::upper (label), getLocalBounds().toFloat().removeFromBottom (16.0f), juce::Justification::centred);
}

void ParamKnob::resized()
{
    auto area = getLocalBounds();
    area.removeFromBottom (34);
    const int size = juce::jmin (area.getWidth(), area.getHeight());
    slider.setBounds (area.withSizeKeepingCentre (size, size));
}

//==============================================================================
ParamSlider::ParamSlider (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& l,
                          const juce::String& tooltip, juce::Colour a, int lw, int vw)
    : param (state.getParameter (paramID)), label (l), accent (a), labelW (lw), valueW (vw)
{
    jassert (param != nullptr);
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setTooltip (tooltip);
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void ParamSlider::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    g.setFont (CCBLookAndFeel::titleFont (12.0f));
    g.setColour (colours::dim);
    g.drawText (CCBLookAndFeel::upper (label), area.removeFromLeft ((float) labelW), juce::Justification::centredLeft);
    g.setFont (CCBLookAndFeel::monoFont (14.0f));
    g.setColour (slider.isMouseOverOrDragging() ? accent : colours::text);
    g.drawText (paramText (param), area.removeFromRight ((float) valueW), juce::Justification::centredRight);
}

void ParamSlider::resized()
{
    auto area = getLocalBounds();
    area.removeFromLeft (labelW);
    area.removeFromRight (valueW + 6);
    slider.setBounds (area);
}

//==============================================================================
ParamNumber::ParamNumber (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& l,
                          const juce::String& tooltip, juce::Colour a, std::function<juce::String (float)> f)
    : param (state.getParameter (paramID)), label (l), accent (a), format (std::move (f))
{
    jassert (param != nullptr);
    setTooltip (tooltip);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    attachment = std::make_unique<juce::ParameterAttachment> (*param, [this] (float v) { value = v; repaint(); });
    attachment->sendInitialUpdate();
}

void ParamNumber::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const bool hot = dragging || isMouseOver();
    if (label.isNotEmpty())
    {
        g.setFont (CCBLookAndFeel::titleFont (12.0f));
        g.setColour (colours::dim);
        const float lw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), CCBLookAndFeel::upper (label)) + 6.0f;
        g.drawText (CCBLookAndFeel::upper (label), area.removeFromLeft (lw), juce::Justification::centredLeft);
    }
    g.setColour (hot ? accent.withAlpha (0.15f) : colours::panel);
    g.fillRoundedRectangle (area.reduced (0.5f), 3.0f);
    g.setColour (hot ? accent : colours::line);
    g.drawRoundedRectangle (area.reduced (0.5f), 3.0f, 1.0f);
    g.setFont (CCBLookAndFeel::monoFont (14.0f));
    g.setColour (hot ? accent : colours::text);
    const auto text = format ? format (value) : paramText (param);
    g.drawText (text, area, juce::Justification::centred);
}

void ParamNumber::mouseDown (const juce::MouseEvent&)
{
    dragStart = value;
    dragging = true;
    attachment->beginGesture();
}

void ParamNumber::mouseDrag (const juce::MouseEvent& e)
{
    const auto range = param->getNormalisableRange();
    const float span = range.end - range.start;
    const float pixelsForRange = e.mods.isShiftDown() ? 1200.0f : 300.0f;
    const float v = range.snapToLegalValue (juce::jlimit (range.start, range.end,
                                                           dragStart - (float) e.getDistanceFromDragStartY() * span / pixelsForRange));
    attachment->setValueAsPartOfGesture (v);
}

void ParamNumber::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
    attachment->endGesture();
    repaint();
}

void ParamNumber::mouseDoubleClick (const juce::MouseEvent&)
{
    attachment->setValueAsCompleteGesture (param->convertFrom0to1 (param->getDefaultValue()));
}

void ParamNumber::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const auto range = param->getNormalisableRange();
    const float step = range.interval > 0.0f ? range.interval : (range.end - range.start) / 100.0f;
    const float d = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : w.deltaX;
    const float dir = d > 0.0f ? 1.0f : -1.0f;
    attachment->setValueAsCompleteGesture (juce::jlimit (range.start, range.end, value + dir * step));
}

//==============================================================================
ParamTwoState::ParamTwoState (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                              const juce::String& on, const juce::String& off,
                              const juce::String& tooltip, juce::Colour accent)
    : onText (on), offText (off)
{
    auto* p = state.getParameter (paramID);
    jassert (p != nullptr);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setToggleState (true, juce::dontSendNotification);
    setTooltip (tooltip);
    attachment = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v)
    {
        isOn = v > 0.5f;
        setButtonText (isOn ? onText : offText);
    });
    attachment->sendInitialUpdate();
    onClick = [this]
    {
        setToggleState (true, juce::dontSendNotification);
        attachment->setValueAsCompleteGesture (isOn ? 0.0f : 1.0f);
    };
}

//==============================================================================
ScaleKeys::ScaleKeys (juce::AudioProcessorValueTreeState& s)
    : state (s),
      root (s.getParameter (ccb::granular::ids::scaleRoot)),
      type (s.getParameter (ccb::granular::ids::scaleType)),
      mask (s.getParameter (ccb::granular::ids::scaleMask))
{
    setTooltip (juce::CharPointer_UTF8 ("Notes de la gamme. Clic : ajouter ou retirer une note (la gamme passe en Perso). "
                                        "Vert = tonique."));
    startTimerHz (10);
}

juce::Rectangle<float> ScaleKeys::keyRect (int note) const
{
    const float w = (float) getWidth() / 12.0f;
    const bool black = juce::String ("010100101010")[note] == '1';
    auto r = juce::Rectangle<float> (note * w, 0.0f, w, (float) getHeight()).reduced (1.0f, 0.0f);
    return black ? r.withHeight (r.getHeight() * 0.68f) : r;
}

int ScaleKeys::keyAt (juce::Point<float> p) const
{
    return juce::jlimit (0, 11, (int) (p.x / ((float) getWidth() / 12.0f)));
}

void ScaleKeys::paint (juce::Graphics& g)
{
    using namespace ccb::granular;
    const int r = juce::roundToInt (root->convertFrom0to1 (root->getValue()));
    const int t = juce::roundToInt (type->convertFrom0to1 (type->getValue()));
    const int m = effectiveScaleMask (t, juce::roundToInt (mask->convertFrom0to1 (mask->getValue())));
    for (int n = 0; n < 12; ++n)
    {
        const auto k = keyRect (n);
        const int degree = ((n - r) % 12 + 12) % 12;
        const bool on = (m >> degree) & 1;
        const bool isRoot = degree == 0;
        const auto c = isRoot ? colours::acid : colours::frost;
        if (on)
        {
            g.setColour (c.withAlpha (0.25f));
            g.fillRoundedRectangle (k.expanded (1.5f), 3.0f);
            g.setColour (c);
            g.fillRoundedRectangle (k, 2.0f);
        }
        else
        {
            g.setColour (k.getHeight() < (float) getHeight() ? juce::Colour (0xff07080b) : colours::panel);
            g.fillRoundedRectangle (k, 2.0f);
            g.setColour (colours::line);
            g.drawRoundedRectangle (k, 2.0f, 1.0f);
        }
    }
}

void ScaleKeys::mouseDown (const juce::MouseEvent& e)
{
    using namespace ccb::granular;
    const int n = keyAt (e.position);
    const int r = juce::roundToInt (root->convertFrom0to1 (root->getValue()));
    const int t = juce::roundToInt (type->convertFrom0to1 (type->getValue()));
    const int degree = ((n - r) % 12 + 12) % 12;
    if (degree == 0)
        return;   // la tonique reste toujours
    int m = effectiveScaleMask (t, juce::roundToInt (mask->convertFrom0to1 (mask->getValue())));
    m ^= 1 << degree;
    setParam (mask, (float) (m | 1));
    setParam (type, (float) persoScaleIndex());
    repaint();
}

} // namespace ccbgran
