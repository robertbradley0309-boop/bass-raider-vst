#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include <array>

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
    RawParameter* phaserEnabled = nullptr;
    RawParameter* phaserRate = nullptr;
    RawParameter* phaserDepth = nullptr;
    RawParameter* phaserFeedback = nullptr;
    RawParameter* phaserMix = nullptr;
    RawParameter* flangerEnabled = nullptr;
    RawParameter* flangerRate = nullptr;
    RawParameter* flangerDepth = nullptr;
    RawParameter* flangerFeedback = nullptr;
    RawParameter* flangerMix = nullptr;
    RawParameter* compressorEnabled = nullptr;
    RawParameter* compressorThreshold = nullptr;
    RawParameter* compressorRatio = nullptr;
    RawParameter* compressorAttack = nullptr;
    RawParameter* compressorRelease = nullptr;
    RawParameter* compressorMakeup = nullptr;
    RawParameter* compressorMix = nullptr;
    RawParameter* equalizerEnabled = nullptr;
    std::array<RawParameter*, 4> equalizerFrequency {};
    std::array<RawParameter*, 4> equalizerGain {};
    std::array<RawParameter*, 4> equalizerQ {};
    RawParameter* stereoEnabled = nullptr;
    RawParameter* stereoWidth = nullptr;
    RawParameter* stereoBalance = nullptr;
    RawParameter* stereoMonoBass = nullptr;
    RawParameter* stereoBassCutoff = nullptr;
    RawParameter* filterEffectEnabled = nullptr;
    RawParameter* filterEffectType = nullptr;
    RawParameter* filterEffectCutoff = nullptr;
    RawParameter* filterEffectResonance = nullptr;
    RawParameter* filterEffectRate = nullptr;
    RawParameter* filterEffectAmount = nullptr;
    RawParameter* filterEffectMix = nullptr;

    struct Biquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        std::array<double, 2> z1 {}, z2 {};
        float process (int channel, float input) noexcept;
        void setPeak (double sampleRate, double frequency, double gainDb, double q) noexcept;
        void setShelf (double sampleRate, double frequency, double gainDb, double q, bool high) noexcept;
    };
    std::array<Biquad, 4> equalizer;

    juce::dsp::Chorus<float> chorus;
    juce::dsp::Phaser<float> phaser;
    juce::dsp::Chorus<float> flanger;
    juce::dsp::Compressor<float> compressor;
    juce::dsp::StateVariableTPTFilter<float> filterEffect;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine { 2 };
    juce::Reverb reverb;
    juce::SmoothedValue<float> distortionMixSmoother;
    juce::SmoothedValue<float> delayMixSmoother;
    juce::SmoothedValue<float> delayTimeSmoother;
    double sampleRate = 44100.0;
    int numChannels = 2;
    double filterEffectPhase = 0.0;
    int lastFilterEffectType = -1;
    std::array<float, 2> stereoSideLowpass {};
};
}
