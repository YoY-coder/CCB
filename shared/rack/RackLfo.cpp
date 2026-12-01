#include "RackLfo.h"
#include "shaper/core/FactoryBank.h"

namespace ccb
{

namespace
{
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
}

RackLfo::RackLfo (int i) : index (i), ids (shaper::ParamIDs::forPrefix (prefix (i)))
{
    store.onChanged = [this] (const auto& patterns) { engine.publish (patterns); };
    resetPatterns();
}

void RackLfo::addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int i)
{
    using namespace juce;
    const auto id = shaper::ParamIDs::forPrefix (prefix (i));
    const String n = "LFO " + String (i + 1) + " ";
    auto pct = [] (float v, int) { return String (roundToInt (v)); };

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.smooth, 1 }, n + "Smooth",
        NormalisableRange<float> (0.0f, 50.0f, 0.01f, 0.4f), 4.0f,
        AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return v < 10.0f ? String (v, 1) : String (roundToInt (v)); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.swing, 1 }, n + "Swing",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (pct)));
    StringArray slots { fr ("Édition") };
    for (int s = 1; s <= shaper::numSlots; ++s) slots.add (String (s));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id.slot, 1 }, n + "Pattern", slots, 0));

    auto notAuto = AudioParameterFloatAttributes().withLabel ("%").withAutomatable (false).withStringFromValueFunction (pct);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.chaos, 1 }, n + "Chaos",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, notAuto));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.density, 1 }, n + fr ("Densité"),
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, notAuto));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id.style, 1 }, n + "Style",
        shaper::Generator::styleNames(), 0, AudioParameterChoiceAttributes().withAutomatable (false)));
    for (auto [pid, name] : { std::pair<String, const char*> { id.lockRhythm, "Lock Rhythm" }, { id.lockLevel, "Lock Levels" },
                              { id.lockShape, "Lock Shapes" }, { id.lockRatchet, "Lock Ratchets" } })
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { pid, 1 }, n + name, false,
                                                          AudioParameterBoolAttributes().withAutomatable (false)));
}

void RackLfo::attach (juce::AudioProcessorValueTreeState& s)
{
    state = &s;
    pSmooth = s.getRawParameterValue (ids.smooth);
    pSwing  = s.getRawParameterValue (ids.swing);
    pSlot   = s.getRawParameterValue (ids.slot);
    jassert (pSmooth && pSwing && pSlot);
}

int RackLfo::getActiveSlot() const
{
    return pSlot != nullptr ? juce::jlimit (0, shaper::numBanks - 1, juce::roundToInt (pSlot->load())) : 0;
}

void RackLfo::setActiveSlot (int slot)
{
    if (state == nullptr) return;
    if (auto* p = state->getParameter (ids.slot))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (0, shaper::numBanks - 1, slot)));
        p->endChangeGesture();
    }
}

void RackLfo::generate()
{
    shaper::Generator::Settings g;
    if (state != nullptr)
    {
        auto get = [this] (const juce::String& id) { auto* v = state->getRawParameterValue (id); return v != nullptr ? v->load() : 0.0f; };
        g.style = (shaper::Generator::Style) juce::jlimit (0, shaper::Generator::numStyles - 1, juce::roundToInt (get (ids.style)));
        g.chaos = get (ids.chaos) * 0.01f;
        g.density = get (ids.density) * 0.01f;
        g.lockRhythm  = get (ids.lockRhythm) > 0.5f;
        g.lockLevel   = get (ids.lockLevel) > 0.5f;
        g.lockShape   = get (ids.lockShape) > 0.5f;
        g.lockRatchet = get (ids.lockRatchet) > 0.5f;
    }
    store.set (shaper::editIndex, shaper::Generator::generate (store.editPattern(), g, rng));
}

void RackLfo::prepare (double sampleRate, int maxBlock)
{
    engine.prepare (sampleRate, maxBlock);
    engine.publish (store.all());
}

void RackLfo::render (float* dest, int n, const shaper::ShaperEngine::Transport& t) noexcept
{
    shaper::ShaperEngine::Settings s;
    s.smoothMs = pSmooth != nullptr ? pSmooth->load() : 4.0f;
    s.swing = pSwing != nullptr ? pSwing->load() * 0.01f : 0.0f;
    s.slot = pSlot != nullptr ? juce::roundToInt (pSlot->load()) : 0;
    engine.renderCurve (dest, n, s, t);
}

juce::ValueTree RackLfo::toTree() const
{
    juce::ValueTree t ("LFO");
    t.setProperty ("index", index, nullptr);
    t.setProperty ("snap", snap, nullptr);
    t.appendChild (store.toTree(), nullptr);
    return t;
}

void RackLfo::fromTree (const juce::ValueTree& t)
{
    snap = (bool) t.getProperty ("snap", true);
    const auto patterns = t.getChildWithName ("Patterns");
    if (patterns.isValid())
        store.fromTree (patterns.createCopy());
    else
        resetPatterns();
}

void RackLfo::resetPatterns()
{
    shaper::PatternStore clean;
    store.fromTree (clean.toTree());
    engine.publish (store.all());
}

} // namespace ccb
