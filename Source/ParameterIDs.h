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
inline constexpr const char* ampAttack = "amp.attack";
inline constexpr const char* ampDecay = "amp.decay";
inline constexpr const char* ampSustain = "amp.sustain";
inline constexpr const char* ampRelease = "amp.release";
}
