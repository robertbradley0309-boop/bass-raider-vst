#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

namespace BassRaider
{
class EffectsProcessor final
{
public:
    explicit EffectsProcessor (juce::AudioProcessorValueTreeState& state);
    void prepare (double sampleRate, int maximumBlockSize, int channels);
    void reset();
    void process (juce::AudioBuffer<float>& buffer) noexcept;

private:
    using RawParameter = std::atomic<float>;
    static float read (const RawParameter* parameter, float fallback) noexcept;

    RawParameter* distortionEnabled = nullptr;
    RawParameter* distortionType = nullptr;
    RawParameter* distortionDrive = nullptr;
    RawParameter* distortionMix = nullptr;
    RawParameter* chorusEnabled = nullptr;
    RawParameter* chorusRate = nullptr;
    RawParameter* chorusDepth = nullptr;
    RawParameter* chorusMix = nullptr;
    RawParameter* delayEnabled = nullptr;
    RawParameter* delayTime = nullptr;
    RawParameter* delayFeedback = nullptr;
    RawParameter* delayMix = nullptr;
    RawParameter* reverbEnabled = nullptr;
    RawParameter* reverbSize = nullptr;
    RawParameter* reverbDamping = nullptr;
    RawParameter* reverbWet = nullptr;
    RawParameter* reverbWidth = nullptr;

    juce::dsp::Chorus<float> chorus;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine { 2 };
    juce::Reverb reverb;
    juce::SmoothedValue<float> distortionMixSmoother;
    juce::SmoothedValue<float> delayMixSmoother;
    juce::SmoothedValue<float> delayTimeSmoother;
    double sampleRate = 44100.0;
    int numChannels = 2;
};
}
