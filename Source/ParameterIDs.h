#pragma once

#include <juce_core/juce_core.h>

namespace BassRaider::ParameterIDs
{
inline juce::String oscillator (int index, const juce::String& parameter)
{
    return "osc" + juce::String (index + 1) + "." + parameter;
}

inline constexpr const char* masterGain = "master.gain";
inline constexpr const char* masterTune = "master.tune";
inline constexpr const char* voiceMode = "voice.mode";
inline constexpr const char* polyphony = "voice.polyphony";
inline constexpr const char* portamento = "voice.portamento";
inline constexpr const char* glideTime = "voice.glideTime";
inline constexpr const char* velocitySensitivity = "voice.velocitySensitivity";
inline constexpr const char* filterEnabled = "filter.enabled";
inline constexpr const char* filterType = "filter.type";
inline constexpr const char* filterCutoff = "filter.cutoff";
inline constexpr const char* filterResonance = "filter.resonance";
inline constexpr const char* filter2Enabled = "filter2.enabled";
inline constexpr const char* filter2Type = "filter2.type";
inline constexpr const char* filter2Cutoff = "filter2.cutoff";
inline constexpr const char* filter2Resonance = "filter2.resonance";
inline constexpr const char* filterRouting = "filter.routing";
inline constexpr const char* filterEnvelopeAttack = "filterEnvelope.attack";
inline constexpr const char* filterEnvelopeDecay = "filterEnvelope.decay";
inline constexpr const char* filterEnvelopeSustain = "filterEnvelope.sustain";
inline constexpr const char* filterEnvelopeRelease = "filterEnvelope.release";
inline constexpr const char* filterEnvelopeAmount = "filterEnvelope.amount";
inline constexpr const char* ampAttack = "amp.attack";
inline constexpr const char* ampDecay = "amp.decay";
inline constexpr const char* ampSustain = "amp.sustain";
inline constexpr const char* ampRelease = "amp.release";

inline juce::String lfo (int index, const juce::String& parameter)
{
    return "lfo" + juce::String (index + 1) + "." + parameter;
}

inline juce::String modulation (int index, const juce::String& parameter)
{
    return "mod" + juce::String (index + 1) + "." + parameter;
}

inline juce::String effect (const juce::String& name, const juce::String& parameter)
{
    return "fx." + name + "." + parameter;
}
}
