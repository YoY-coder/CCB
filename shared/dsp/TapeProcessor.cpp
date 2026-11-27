#include "TapeProcessor.h"

namespace ccb
{

using APVTS = juce::AudioProcessorValueTreeState;

static juce::NormalisableRange<float> percentRange() { return { 0.0f, 100.0f, 0.1f }; }

void TapeProcessor::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    const auto pct = AudioParameterFloatAttributes().withLabel ("%");

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::drive, 1 }, "Drive",
                                                       percentRange(), 35.0f, pct));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::speed, 1 }, "Speed",
                                                        StringArray { "7.5 ips", "15 ips", "30 ips" }, 1));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::tone, 1 }, "Tone",
                                                       NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::wow, 1 }, "Wow",
                                                       percentRange(), 20.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::flutter, 1 }, "Flutter",
                                                       percentRange(), 15.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::wowRate, 1 }, "Wow Rate",
                                                       NormalisableRange<float> (0.3f, 2.0f, 0.01f), 0.8f,
                                                       AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::stereoDrift, 1 }, "Stereo Drift",
                                                       percentRange(), 30.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::hiss, 1 }, "Hiss",
                                                       percentRange(), 0.0f, pct));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::autoGain, 1 }, "Auto Gain", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::oversampling, 1 }, "Oversampling",
                                                        StringArray { "1x", "2x", "4x" }, 1));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::mix, 1 }, "Mix",
                                                       percentRange(), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Output",
                                                       NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                                                       AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::bypass, 1 }, "Bypass", false));
}

void TapeProcessor::attach (APVTS& state)
{
    params.drive        = state.getRawParameterValue (IDs::drive);
    params.speed        = state.getRawParameterValue (IDs::speed);
    params.tone         = state.getRawParameterValue (IDs::tone);
    params.wow          = state.getRawParameterValue (IDs::wow);
    params.flutter      = state.getRawParameterValue (IDs::flutter);
    params.wowRate      = state.getRawParameterValue (IDs::wowRate);
    params.stereoDrift  = state.getRawParameterValue (IDs::stereoDrift);
    params.hiss         = state.getRawParameterValue (IDs::hiss);
    params.autoGain     = state.getRawParameterValue (IDs::autoGain);
    params.oversampling = state.getRawParameterValue (IDs::oversampling);
    params.mix          = state.getRawParameterValue (IDs::mix);
    params.output       = state.getRawParameterValue (IDs::output);
    params.bypass       = state.getRawParameterValue (IDs::bypass);
    isAttached = true;
}

TapeProcessor::Settings TapeProcessor::readSettings() const noexcept
{
    if (! isAttached)
        return manual;

    Settings s;
    s.drive        = params.drive->load() * 0.01f;
    s.speed        = static_cast<Speed> (juce::jlimit (0, 2, (int) params.speed->load()));
    s.tone         = params.tone->load() * 0.01f;
    s.wow          = params.wow->load() * 0.01f;
    s.flutter      = params.flutter->load() * 0.01f;
    s.wowRate      = params.wowRate->load();
    s.stereoDrift  = params.stereoDrift->load() * 0.01f;
    s.hiss         = params.hiss->load() * 0.01f;
    s.autoGain     = params.autoGain->load() > 0.5f;
    s.oversampling = static_cast<Oversampling> (juce::jlimit (0, 2, (int) params.oversampling->load()));
    s.mix          = params.mix->load() * 0.01f;
    s.outputDb     = params.output->load();
    s.bypass       = params.bypass->load() > 0.5f;
    return s;
}

void TapeProcessor::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate;
    maxBlockSize = maximumBlockSize;
    latencySamples = 0; // etape 1 : traitement neutre
    reset();
}

void TapeProcessor::reset()
{
}

void TapeProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    // Etape 1 : squelette, le signal passe sans traitement.
    juce::ignoreUnused (buffer);
}

} // namespace ccb
