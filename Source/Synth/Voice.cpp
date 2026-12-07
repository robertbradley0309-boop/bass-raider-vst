#include "Voice.h"
#include "../ParameterIDs.h"

#include <algorithm>
#include <cmath>

namespace BassRaider
{
namespace
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;
constexpr double midiA4 = 440.0;
constexpr int maxUnisonVoices = 7;

float equalPowerLeft (float pan) noexcept
{
    const auto normalized = juce::jlimit (0.0f, 1.0f, 0.5f * (pan + 1.0f));
    return std::cos (normalized * juce::MathConstants<float>::halfPi);
}

float equalPowerRight (float pan) noexcept
{
    const auto normalized = juce::jlimit (0.0f, 1.0f, 0.5f * (pan + 1.0f));
    return std::sin (normalized * juce::MathConstants<float>::halfPi);
}
}

SynthVoice::SynthVoice (juce::AudioProcessorValueTreeState& state)
{
    for (int i = 0; i < static_cast<int> (oscillators.size()); ++i)
    {
        auto& osc = oscillators[static_cast<size_t> (i)];
        osc.enabled   = state.getRawParameterValue (ParameterIDs::oscillator (i, "enabled"));
        osc.waveform  = state.getRawParameterValue (ParameterIDs::oscillator (i, "waveform"));
        osc.level     = state.getRawParameterValue (ParameterIDs::oscillator (i, "level"));
        osc.pan       = state.getRawParameterValue (ParameterIDs::oscillator (i, "pan"));
        osc.octave    = state.getRawParameterValue (ParameterIDs::oscillator (i, "octave"));
        osc.semitone  = state.getRawParameterValue (ParameterIDs::oscillator (i, "semitone"));
        osc.fine      = state.getRawParameterValue (ParameterIDs::oscillator (i, "fine"));
        osc.phase     = state.getRawParameterValue (ParameterIDs::oscillator (i, "phase"));
        osc.pulseWidth = state.getRawParameterValue (ParameterIDs::oscillator (i, "pulseWidth"));
        osc.unison    = state.getRawParameterValue (ParameterIDs::oscillator (i, "unison"));
        osc.detune    = state.getRawParameterValue (ParameterIDs::oscillator (i, "detune"));
        osc.spread    = state.getRawParameterValue (ParameterIDs::oscillator (i, "spread"));
    }

    masterTune = state.getRawParameterValue (ParameterIDs::masterTune);
    portamento = state.getRawParameterValue (ParameterIDs::portamento);
    glideTime = state.getRawParameterValue (ParameterIDs::glideTime);
    velocitySensitivity = state.getRawParameterValue (ParameterIDs::velocitySensitivity);
    filterEnabled = state.getRawParameterValue (ParameterIDs::filterEnabled);
    filterType = state.getRawParameterValue (ParameterIDs::filterType);
    filterCutoff = state.getRawParameterValue (ParameterIDs::filterCutoff);
    filterResonance = state.getRawParameterValue (ParameterIDs::filterResonance);
    attack = state.getRawParameterValue (ParameterIDs::ampAttack);
    decay = state.getRawParameterValue (ParameterIDs::ampDecay);
    sustain = state.getRawParameterValue (ParameterIDs::ampSustain);
    release = state.getRawParameterValue (ParameterIDs::ampRelease);
}

float SynthVoice::read (const RawParameter* parameter, float fallback) noexcept
{
    return parameter != nullptr ? parameter->load (std::memory_order_relaxed) : fallback;
}

bool SynthVoice::canPlaySound (juce::SynthesiserSound* sound)
{
    return dynamic_cast<SynthSound*> (sound) != nullptr;
}

void SynthVoice::setCurrentPlaybackSampleRate (double newRate)
{
    juce::SynthesiserVoice::setCurrentPlaybackSampleRate (newRate);
    sampleRate = juce::jmax (1.0, newRate);
    ampEnvelope.setSampleRate (sampleRate);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = 2048;
    spec.numChannels = 2;
    filter.prepare (spec);
    filterMix.reset (sampleRate, 0.01);
    filterMix.setCurrentAndTargetValue (read (filterEnabled, 1.0f) >= 0.5f ? 1.0f : 0.0f);
    smoothedCutoff.reset (sampleRate, 0.02);
    smoothedResonance.reset (sampleRate, 0.02);
    smoothedCutoff.setCurrentAndTargetValue (read (filterCutoff, 12000.0f));
    smoothedResonance.setCurrentAndTargetValue (read (filterResonance, 0.707f));
}

void SynthVoice::startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int pitchWheelPosition)
{
    currentMidiNote = static_cast<double> (midiNoteNumber);
    targetMidiNote = currentMidiNote;
    glideSamplesRemaining = 0;
    const auto sensitivity = juce::jlimit (0.0f, 1.0f, read (velocitySensitivity, 0.75f));
    velocityLevel = (1.0f - sensitivity) + sensitivity * juce::jlimit (0.0f, 1.0f, velocity);
    pitchWheelMoved (pitchWheelPosition);
    modWheel = 0.0f;
    aftertouch = 0.0f;

    for (size_t i = 0; i < oscillators.size(); ++i)
    {
        const auto initialPhase = static_cast<double> (read (oscillators[i].phase, 0.0f));
        for (int voice = 0; voice < maxUnisonVoices; ++voice)
        {
            const auto phase = std::fmod (initialPhase + static_cast<double> (voice) * 0.6180339887498948, 1.0);
            phases[i][static_cast<size_t> (voice)] = phase;
            triangleStates[i][static_cast<size_t> (voice)] = static_cast<float> (1.0 - 4.0 * std::abs (phase - 0.5));
        }
    }

    juce::ADSR::Parameters envelope;
    envelope.attack = juce::jlimit (0.001f, 10.0f, read (attack, 0.005f));
    envelope.decay = juce::jlimit (0.001f, 10.0f, read (decay, 0.15f));
    envelope.sustain = juce::jlimit (0.0f, 1.0f, read (sustain, 0.8f));
    envelope.release = juce::jlimit (0.005f, 15.0f, read (release, 0.25f));
    ampEnvelope.setParameters (envelope);
    ampEnvelope.reset();
    ampEnvelope.noteOn();
    filter.reset();
}

void SynthVoice::continueNote (int midiNoteNumber, float velocity, bool retriggerEnvelope) noexcept
{
    targetMidiNote = static_cast<double> (midiNoteNumber);
    const auto useGlide = read (portamento, 0.0f) >= 0.5f;
    const auto duration = juce::jlimit (0.001f, 2.0f, read (glideTime, 0.08f));
    glideSamplesRemaining = useGlide
        ? std::max<int64_t> (1, static_cast<int64_t> (duration * sampleRate))
        : 0;
    if (glideSamplesRemaining == 0)
        currentMidiNote = targetMidiNote;

    const auto sensitivity = juce::jlimit (0.0f, 1.0f, read (velocitySensitivity, 0.75f));
    velocityLevel = (1.0f - sensitivity) + sensitivity * juce::jlimit (0.0f, 1.0f, velocity);

    if (retriggerEnvelope)
    {
        ampEnvelope.reset();
        ampEnvelope.noteOn();
    }
}

void SynthVoice::stopNote (float, bool allowTailOff)
{
    if (allowTailOff)
    {
        ampEnvelope.noteOff();
        return;
    }

    ampEnvelope.reset();
    filter.reset();
    clearCurrentNote();
}

void SynthVoice::pitchWheelMoved (int newPitchWheelValue)
{
    const auto normalized = (static_cast<float> (newPitchWheelValue) - 8192.0f) / 8192.0f;
    pitchBendSemitones = juce::jlimit (-1.0f, 1.0f, normalized) * 2.0f;
}

void SynthVoice::controllerMoved (int controllerNumber, int newControllerValue)
{
    if (controllerNumber == 1)
        modWheel = juce::jlimit (0.0f, 1.0f, static_cast<float> (newControllerValue) / 127.0f);

    if (controllerNumber == 64)
        setSustainPedalDown (newControllerValue >= 64);
}

void SynthVoice::aftertouchChanged (int newAftertouchValue)
{
    aftertouch = juce::jlimit (0.0f, 1.0f, static_cast<float> (newAftertouchValue) / 127.0f);
}

double SynthVoice::polyBlep (double phase, double increment) noexcept
{
    if (increment <= 0.0)
        return 0.0;

    if (phase < increment)
    {
        phase /= increment;
        return phase + phase - phase * phase - 1.0;
    }

    if (phase > 1.0 - increment)
    {
        phase = (phase - 1.0) / increment;
        return phase * phase + phase + phase + 1.0;
    }

    return 0.0;
}

float SynthVoice::renderWaveform (int waveform, double phase, double increment, float pulseWidth,
                                  float& triangleState) noexcept
{
    switch (waveform)
    {
        case 0: return static_cast<float> (std::sin (phase * twoPi));
        case 1:
        {
            auto square = phase < 0.5 ? 1.0 : -1.0;
            square += polyBlep (phase, increment);
            square -= polyBlep (std::fmod (phase + 0.5, 1.0), increment);
            triangleState = juce::jlimit (-1.0f, 1.0f,
                                          triangleState + static_cast<float> (square * 4.0 * increment));
            return triangleState;
        }
        case 2: return static_cast<float> (2.0 * phase - 1.0 - polyBlep (phase, increment));
        case 3:
        {
            auto value = phase < 0.5 ? 1.0 : -1.0;
            value += polyBlep (phase, increment);
            value -= polyBlep (std::fmod (phase + 0.5, 1.0), increment);
            return static_cast<float> (value);
        }
        case 4:
        {
            auto edge = phase - static_cast<double> (pulseWidth);
            if (edge < 0.0)
                edge += 1.0;
            auto value = phase < pulseWidth ? 1.0 : -1.0;
            value += polyBlep (phase, increment);
            value -= polyBlep (edge, increment);
            return static_cast<float> (value);
        }
        case 5: return random.nextFloat() * 2.0f - 1.0f;
        default: return 0.0f;
    }
}

juce::dsp::StateVariableTPTFilter<float>::Type SynthVoice::getFilterType (int choice) noexcept
{
    switch (choice)
    {
        case 1: return juce::dsp::StateVariableTPTFilter<float>::Type::bandpass;
        case 2: return juce::dsp::StateVariableTPTFilter<float>::Type::highpass;
        default: return juce::dsp::StateVariableTPTFilter<float>::Type::lowpass;
    }
}

void SynthVoice::renderNextBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    if (! isVoiceActive() || outputBuffer.getNumChannels() == 0)
        return;

    const auto channels = outputBuffer.getNumChannels();
    auto* left = outputBuffer.getWritePointer (0);
    auto* right = channels > 1 ? outputBuffer.getWritePointer (1) : left;
    const auto masterCents = read (masterTune, 0.0f);

    for (int sampleIndex = startSample; sampleIndex < startSample + numSamples; ++sampleIndex)
    {
        if (glideSamplesRemaining > 0)
        {
            currentMidiNote += (targetMidiNote - currentMidiNote) / static_cast<double> (glideSamplesRemaining);
            --glideSamplesRemaining;
        }
        else
        {
            currentMidiNote = targetMidiNote;
        }

        float leftSum = 0.0f;
        float rightSum = 0.0f;
        float totalLevel = 0.0f;

        for (size_t oscIndex = 0; oscIndex < oscillators.size(); ++oscIndex)
        {
            const auto& osc = oscillators[oscIndex];
            if (read (osc.enabled, oscIndex == 0 ? 1.0f : 0.0f) < 0.5f)
                continue;

            const auto level = juce::jlimit (0.0f, 1.0f, read (osc.level, oscIndex == 0 ? 0.8f : 0.0f));
            if (level <= 0.0001f)
                continue;

            const auto waveform = juce::roundToInt (read (osc.waveform, 2.0f));
            const auto octave = read (osc.octave, 0.0f);
            const auto semitone = read (osc.semitone, 0.0f);
            const auto fine = read (osc.fine, 0.0f);
            const auto detune = juce::jlimit (0.0f, 100.0f, read (osc.detune, 12.0f));
            const auto requestedUnison = juce::jlimit (1, maxUnisonVoices, juce::roundToInt (read (osc.unison, 1.0f)));
            const auto unisonCount = waveform == 6 ? juce::jmax (5, requestedUnison) : requestedUnison;
            const auto baseNote = currentMidiNote + static_cast<double> (octave * 12.0f + semitone + pitchBendSemitones);
            const auto baseFrequency = midiA4 * std::pow (2.0, (baseNote - 69.0 + (static_cast<double> (fine + masterCents) / 100.0)) / 12.0);
            const auto basePan = juce::jlimit (-1.0f, 1.0f, read (osc.pan, 0.0f));
            const auto spread = juce::jlimit (0.0f, 1.0f, read (osc.spread, 0.5f));
            const auto pulseWidth = juce::jlimit (0.05f, 0.95f, read (osc.pulseWidth, 0.5f));
            const auto unisonDenominator = static_cast<float> (unisonCount);

            for (int unisonVoice = 0; unisonVoice < unisonCount; ++unisonVoice)
            {
                const auto position = unisonCount == 1 ? 0.0f : (static_cast<float> (unisonVoice) / (unisonDenominator - 1.0f)) * 2.0f - 1.0f;
                const auto voiceFrequency = baseFrequency * std::pow (2.0, (static_cast<double> (position * detune)) / 1200.0);
                const auto increment = juce::jlimit (0.0, 0.49, voiceFrequency / sampleRate);
                auto& phase = phases[oscIndex][static_cast<size_t> (unisonVoice)];
                const auto voiceWaveform = waveform == 6 ? 2 : waveform;
                auto& triangleState = triangleStates[oscIndex][static_cast<size_t> (unisonVoice)];
                auto value = renderWaveform (voiceWaveform, phase, increment, pulseWidth, triangleState);
                phase += increment;
                if (phase >= 1.0)
                    phase -= 1.0;

                const auto voicePan = juce::jlimit (-1.0f, 1.0f, basePan + position * spread);
                const auto unisonGain = 1.0f / std::sqrt (unisonDenominator);
                const auto voiceLevel = value * level * unisonGain;
                leftSum += voiceLevel * equalPowerLeft (voicePan);
                rightSum += voiceLevel * equalPowerRight (voicePan);
            }

            totalLevel += level;
        }

        if (totalLevel > 1.0f)
        {
            leftSum /= totalLevel;
            rightSum /= totalLevel;
        }

        const auto filterTarget = read (filterEnabled, 1.0f) >= 0.5f ? 1.0f : 0.0f;
        if (filterMix.getTargetValue() != filterTarget)
            filterMix.setTargetValue (filterTarget);
        auto typeChoice = juce::roundToInt (read (filterType, 0.0f));
        if (typeChoice != lastFilterType)
        {
            filter.setType (getFilterType (typeChoice));
            lastFilterType = typeChoice;
        }

        const auto cutoffTarget = juce::jlimit (20.0f, 20000.0f, read (filterCutoff, 12000.0f));
        if (std::abs (cutoffTarget - lastCutoffTarget) > 0.1f)
        {
            smoothedCutoff.setTargetValue (cutoffTarget);
            lastCutoffTarget = cutoffTarget;
        }
        const auto resonanceTarget = juce::jlimit (0.1f, 1.4f, read (filterResonance, 0.707f));
        if (std::abs (resonanceTarget - lastResonanceTarget) > 0.001f)
        {
            smoothedResonance.setTargetValue (resonanceTarget);
            lastResonanceTarget = resonanceTarget;
        }

        filter.setCutoffFrequency (smoothedCutoff.getNextValue());
        filter.setResonance (smoothedResonance.getNextValue());
        const auto wetLeft = filter.processSample (0, leftSum);
        const auto wetRight = filter.processSample (1, rightSum);
        const auto filterAmount = filterMix.getNextValue();
        const auto filteredLeft = leftSum + (wetLeft - leftSum) * filterAmount;
        const auto filteredRight = rightSum + (wetRight - rightSum) * filterAmount;

        const auto envelope = ampEnvelope.getNextSample();
        left[sampleIndex] += filteredLeft * envelope * velocityLevel;
        if (channels > 1)
            right[sampleIndex] += filteredRight * envelope * velocityLevel;

        if (! ampEnvelope.isActive())
        {
            clearCurrentNote();
            break;
        }
    }
}
}

