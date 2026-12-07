#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "LFO.h"

#include <array>
#include <atomic>

namespace BassRaider
{
class SynthSound final : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

class SynthVoice final : public juce::SynthesiserVoice
{
public:
    explicit SynthVoice (juce::AudioProcessorValueTreeState& state);

    bool canPlaySound (juce::SynthesiserSound* sound) override;
    void startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int pitchWheelPosition) override;
    void continueNote (int midiNoteNumber, float velocity, bool retriggerEnvelope) noexcept;
    void stopNote (float velocity, bool allowTailOff) override;
    void pitchWheelMoved (int newPitchWheelValue) override;
    void controllerMoved (int controllerNumber, int newControllerValue) override;
    void aftertouchChanged (int newAftertouchValue) override;
    void channelPressureChanged (int newChannelPressureValue) override;
    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override;
    void setCurrentPlaybackSampleRate (double newRate) override;

private:
    using RawParameter = std::atomic<float>;

    struct OscillatorParameters
    {
        RawParameter* enabled = nullptr;
        RawParameter* waveform = nullptr;
        RawParameter* level = nullptr;
        RawParameter* pan = nullptr;
        RawParameter* octave = nullptr;
        RawParameter* semitone = nullptr;
        RawParameter* fine = nullptr;
        RawParameter* phase = nullptr;
        RawParameter* pulseWidth = nullptr;
        RawParameter* unison = nullptr;
        RawParameter* detune = nullptr;
        RawParameter* spread = nullptr;
    };

    struct LFOParameters
    {
        RawParameter* waveform = nullptr;
        RawParameter* rate = nullptr;
        RawParameter* phase = nullptr;
        RawParameter* amount = nullptr;
        RawParameter* retrigger = nullptr;
        RawParameter* unipolar = nullptr;
    };

    struct ModulationParameters
    {
        RawParameter* enabled = nullptr;
        RawParameter* source = nullptr;
        RawParameter* destination = nullptr;
        RawParameter* amount = nullptr;
        RawParameter* invert = nullptr;
    };

    static float read (const RawParameter* parameter, float fallback) noexcept;
    static double polyBlep (double phase, double increment) noexcept;
    float renderWaveform (int waveform, double phase, double increment, float pulseWidth,
                          float& triangleState) noexcept;
    static juce::dsp::StateVariableTPTFilter<float>::Type getFilterType (int choice) noexcept;

    std::array<OscillatorParameters, 4> oscillators;
    std::array<LFOParameters, 4> lfoParameters;
    std::array<LFO, 4> lfos;
    std::array<ModulationParameters, 16> modulationRoutes;
    RawParameter* masterTune = nullptr;
    RawParameter* voiceMode = nullptr;
    RawParameter* portamento = nullptr;
    RawParameter* glideTime = nullptr;
    RawParameter* velocitySensitivity = nullptr;
    RawParameter* filterEnabled = nullptr;
    RawParameter* filterType = nullptr;
    RawParameter* filterCutoff = nullptr;
    RawParameter* filterResonance = nullptr;
    RawParameter* filter2Enabled = nullptr;
    RawParameter* filter2Type = nullptr;
    RawParameter* filter2Cutoff = nullptr;
    RawParameter* filter2Resonance = nullptr;
    RawParameter* filterRouting = nullptr;
    RawParameter* filterEnvelopeAttack = nullptr;
    RawParameter* filterEnvelopeDecay = nullptr;
    RawParameter* filterEnvelopeSustain = nullptr;
    RawParameter* filterEnvelopeRelease = nullptr;
    RawParameter* filterEnvelopeAmount = nullptr;
    RawParameter* attack = nullptr;
    RawParameter* decay = nullptr;
    RawParameter* sustain = nullptr;
    RawParameter* release = nullptr;

    juce::ADSR ampEnvelope;
    juce::ADSR filterEnvelope;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::dsp::StateVariableTPTFilter<float> filter2;
    juce::dsp::StateVariableTPTFilter<float> filter2Serial;
    juce::SmoothedValue<float> filterMix;
    juce::SmoothedValue<float> filter2Mix;
    std::array<juce::SmoothedValue<float>, 4> filterRouteGains;
    juce::SmoothedValue<float> smoothedCutoff;
    juce::SmoothedValue<float> smoothedResonance;
    juce::SmoothedValue<float> smoothedCutoff2;
    juce::SmoothedValue<float> smoothedResonance2;
    juce::Random random { 0x42524149 };
    std::array<std::array<double, 7>, 4> phases {};
    std::array<std::array<float, 7>, 4> triangleStates {};
    std::array<float, 4> pinkNoiseState {};

    float velocityLevel = 1.0f;
    float modWheel = 0.0f;
    float aftertouch = 0.0f;
    float pitchBendSemitones = 0.0f;
    double vibratoPhase = 0.0;
    double currentMidiNote = 60.0;
    double targetMidiNote = 60.0;
    int64_t glideSamplesRemaining = 0;
    float lastCutoffTarget = -1.0f;
    float lastResonanceTarget = -1.0f;
    float lastCutoff2Target = -1.0f;
    float lastResonance2Target = -1.0f;
    int lastFilterType = -1;
    int lastFilterType2 = -1;
    int lastFilterRouting = -1;
    double sampleRate = 44100.0;
};
}
