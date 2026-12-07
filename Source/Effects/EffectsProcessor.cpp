#include "EffectsProcessor.h"
#include "../ParameterIDs.h"

#include <array>
#include <cmath>

namespace BassRaider
{
EffectsProcessor::EffectsProcessor (juce::AudioProcessorValueTreeState& state)
{
    distortionEnabled = state.getRawParameterValue (ParameterIDs::effect ("distortion", "enabled"));
    distortionType = state.getRawParameterValue (ParameterIDs::effect ("distortion", "type"));
    distortionDrive = state.getRawParameterValue (ParameterIDs::effect ("distortion", "drive"));
    distortionMix = state.getRawParameterValue (ParameterIDs::effect ("distortion", "mix"));
    chorusEnabled = state.getRawParameterValue (ParameterIDs::effect ("chorus", "enabled"));
    chorusRate = state.getRawParameterValue (ParameterIDs::effect ("chorus", "rate"));
    chorusDepth = state.getRawParameterValue (ParameterIDs::effect ("chorus", "depth"));
    chorusMix = state.getRawParameterValue (ParameterIDs::effect ("chorus", "mix"));
    delayEnabled = state.getRawParameterValue (ParameterIDs::effect ("delay", "enabled"));
    delayTime = state.getRawParameterValue (ParameterIDs::effect ("delay", "timeMs"));
    delayFeedback = state.getRawParameterValue (ParameterIDs::effect ("delay", "feedback"));
    delayMix = state.getRawParameterValue (ParameterIDs::effect ("delay", "mix"));
    reverbEnabled = state.getRawParameterValue (ParameterIDs::effect ("reverb", "enabled"));
    reverbSize = state.getRawParameterValue (ParameterIDs::effect ("reverb", "size"));
    reverbDamping = state.getRawParameterValue (ParameterIDs::effect ("reverb", "damping"));
    reverbWet = state.getRawParameterValue (ParameterIDs::effect ("reverb", "wet"));
    reverbWidth = state.getRawParameterValue (ParameterIDs::effect ("reverb", "width"));
    phaserEnabled = state.getRawParameterValue (ParameterIDs::effect ("phaser", "enabled"));
    phaserRate = state.getRawParameterValue (ParameterIDs::effect ("phaser", "rate"));
    phaserDepth = state.getRawParameterValue (ParameterIDs::effect ("phaser", "depth"));
    phaserFeedback = state.getRawParameterValue (ParameterIDs::effect ("phaser", "feedback"));
    phaserMix = state.getRawParameterValue (ParameterIDs::effect ("phaser", "mix"));
    flangerEnabled = state.getRawParameterValue (ParameterIDs::effect ("flanger", "enabled"));
    flangerRate = state.getRawParameterValue (ParameterIDs::effect ("flanger", "rate"));
    flangerDepth = state.getRawParameterValue (ParameterIDs::effect ("flanger", "depth"));
    flangerFeedback = state.getRawParameterValue (ParameterIDs::effect ("flanger", "feedback"));
    flangerMix = state.getRawParameterValue (ParameterIDs::effect ("flanger", "mix"));
    compressorEnabled = state.getRawParameterValue (ParameterIDs::effect ("compressor", "enabled"));
    compressorThreshold = state.getRawParameterValue (ParameterIDs::effect ("compressor", "threshold"));
    compressorRatio = state.getRawParameterValue (ParameterIDs::effect ("compressor", "ratio"));
    compressorAttack = state.getRawParameterValue (ParameterIDs::effect ("compressor", "attack"));
    compressorRelease = state.getRawParameterValue (ParameterIDs::effect ("compressor", "release"));
    compressorMakeup = state.getRawParameterValue (ParameterIDs::effect ("compressor", "makeup"));
    compressorMix = state.getRawParameterValue (ParameterIDs::effect ("compressor", "mix"));

    equalizerEnabled = state.getRawParameterValue (ParameterIDs::effect ("eq", "enabled"));
    const std::array<juce::String, 4> bands { "lowShelf", "lowMid", "highMid", "highShelf" };
    for (size_t i = 0; i < bands.size(); ++i)
    {
        equalizerFrequency[i] = state.getRawParameterValue (ParameterIDs::effect ("eq", bands[i] + ".frequency"));
        equalizerGain[i] = state.getRawParameterValue (ParameterIDs::effect ("eq", bands[i] + ".gain"));
        equalizerQ[i] = state.getRawParameterValue (ParameterIDs::effect ("eq", bands[i] + ".q"));
    }
    stereoEnabled = state.getRawParameterValue (ParameterIDs::effect ("stereo", "enabled"));
    stereoWidth = state.getRawParameterValue (ParameterIDs::effect ("stereo", "width"));
    stereoBalance = state.getRawParameterValue (ParameterIDs::effect ("stereo", "balance"));
    stereoMonoBass = state.getRawParameterValue (ParameterIDs::effect ("stereo", "monoBass"));
    stereoBassCutoff = state.getRawParameterValue (ParameterIDs::effect ("stereo", "bassCutoff"));
    filterEffectEnabled = state.getRawParameterValue (ParameterIDs::effect ("filter", "enabled"));
    filterEffectType = state.getRawParameterValue (ParameterIDs::effect ("filter", "type"));
    filterEffectCutoff = state.getRawParameterValue (ParameterIDs::effect ("filter", "cutoff"));
    filterEffectResonance = state.getRawParameterValue (ParameterIDs::effect ("filter", "resonance"));
    filterEffectRate = state.getRawParameterValue (ParameterIDs::effect ("filter", "rate"));
    filterEffectAmount = state.getRawParameterValue (ParameterIDs::effect ("filter", "amount"));
    filterEffectMix = state.getRawParameterValue (ParameterIDs::effect ("filter", "mix"));
}

float EffectsProcessor::read (const RawParameter* parameter, float fallback) noexcept
{
    return parameter != nullptr ? parameter->load (std::memory_order_relaxed) : fallback;
}

float EffectsProcessor::Biquad::process (int channel, float input) noexcept
{
    const auto output = b0 * input + z1[static_cast<size_t> (channel)];
    z1[static_cast<size_t> (channel)] = b1 * input - a1 * output + z2[static_cast<size_t> (channel)];
    z2[static_cast<size_t> (channel)] = b2 * input - a2 * output;
    return static_cast<float> (output);
}

void EffectsProcessor::Biquad::setPeak (double rate, double frequency, double gainDb, double q) noexcept
{
    const auto a = std::pow (10.0, gainDb / 40.0);
    const auto omega = juce::MathConstants<double>::twoPi * frequency / rate;
    const auto sine = std::sin (omega);
    const auto cosine = std::cos (omega);
    const auto alpha = sine / (2.0 * q);
    const auto a0 = 1.0 + alpha / a;
    b0 = (1.0 + alpha * a) / a0;
    b1 = (-2.0 * cosine) / a0;
    b2 = (1.0 - alpha * a) / a0;
    a1 = (-2.0 * cosine) / a0;
    a2 = (1.0 - alpha / a) / a0;
}

void EffectsProcessor::Biquad::setShelf (double rate, double frequency, double gainDb,
                                          double q, bool high) noexcept
{
    const auto a = std::pow (10.0, gainDb / 40.0);
    const auto omega = juce::MathConstants<double>::twoPi * frequency / rate;
    const auto sine = std::sin (omega);
    const auto cosine = std::cos (omega);
    const auto alpha = sine * 0.5 * std::sqrt ((a + 1.0 / a) * (1.0 / q - 1.0) + 2.0);
    const auto root = 2.0 * std::sqrt (a) * alpha;
    double b0n = 0.0, b1n = 0.0, b2n = 0.0, a0 = 0.0, a1n = 0.0, a2n = 0.0;
    if (! high)
    {
        b0n = a * ((a + 1.0) - (a - 1.0) * cosine + root);
        b1n = 2.0 * a * ((a - 1.0) - (a + 1.0) * cosine);
        b2n = a * ((a + 1.0) - (a - 1.0) * cosine - root);
        a0 = (a + 1.0) + (a - 1.0) * cosine + root;
        a1n = -2.0 * ((a - 1.0) + (a + 1.0) * cosine);
        a2n = (a + 1.0) + (a - 1.0) * cosine - root;
    }
    else
    {
        b0n = a * ((a + 1.0) + (a - 1.0) * cosine + root);
        b1n = -2.0 * a * ((a - 1.0) + (a + 1.0) * cosine);
        b2n = a * ((a + 1.0) + (a - 1.0) * cosine - root);
        a0 = (a + 1.0) - (a - 1.0) * cosine + root;
        a1n = 2.0 * ((a - 1.0) - (a + 1.0) * cosine);
        a2n = (a + 1.0) - (a - 1.0) * cosine - root;
    }
    b0 = b0n / a0;
    b1 = b1n / a0;
    b2 = b2n / a0;
    a1 = a1n / a0;
    a2 = a2n / a0;
}

void EffectsProcessor::prepare (double newSampleRate, int maximumBlockSize, int channels)
{
    sampleRate = juce::jmax (1.0, newSampleRate);
    numChannels = juce::jlimit (1, 2, channels);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (juce::jmax (1, maximumBlockSize));
    spec.numChannels = static_cast<juce::uint32> (numChannels);
    chorus.prepare (spec);
    phaser.prepare (spec);
    flanger.prepare (spec);
    compressor.prepare (spec);
    filterEffect.prepare (spec);
    delayLine.prepare (spec);
    delayLine.setMaximumDelayInSamples (static_cast<int> (sampleRate * 2.0));
    reverb.setSampleRate (sampleRate);
    reverb.reset();
    phaser.reset();
    flanger.reset();
    compressor.reset();
    filterEffect.reset();
    stereoSideLowpass.fill (0.0f);
    filterEffectPhase = 0.0;
    lastFilterEffectType = -1;

    distortionMixSmoother.reset (sampleRate, 0.01);
    distortionMixSmoother.setCurrentAndTargetValue (read (distortionMix, 0.5f));
    delayMixSmoother.reset (sampleRate, 0.01);
    delayMixSmoother.setCurrentAndTargetValue (read (delayMix, 0.25f));
    delayTimeSmoother.reset (sampleRate, 0.03);
    delayTimeSmoother.setCurrentAndTargetValue (read (delayTime, 375.0f));
}

void EffectsProcessor::reset()
{
    chorus.reset();
    phaser.reset();
    flanger.reset();
    compressor.reset();
    filterEffect.reset();
    delayLine.reset();
    reverb.reset();
    stereoSideLowpass.fill (0.0f);
    filterEffectPhase = 0.0;
}

void EffectsProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const auto channels = juce::jmin (numChannels, buffer.getNumChannels());
    const auto samples = buffer.getNumSamples();
    if (channels == 0 || samples == 0)
        return;

    if (read (distortionEnabled, 0.0f) >= 0.5f)
    {
        const auto drive = juce::Decibels::decibelsToGain (juce::jlimit (0.0f, 36.0f, read (distortionDrive, 6.0f)));
        const auto outputCompensation = 1.0f / std::sqrt (juce::jmax (1.0f, drive));
        const auto type = juce::jlimit (0, 5, juce::roundToInt (read (distortionType, 0.0f)));
        distortionMixSmoother.setTargetValue (juce::jlimit (0.0f, 1.0f, read (distortionMix, 0.5f)));
        for (int sample = 0; sample < samples; ++sample)
        {
            const auto mix = distortionMixSmoother.getNextValue();
            for (int channel = 0; channel < channels; ++channel)
            {
                auto* data = buffer.getWritePointer (channel);
                const auto dry = data[sample];
                const auto driven = dry * drive;
                float wet = 0.0f;
                switch (type)
                {
                    case 0: wet = std::atan (driven) * (2.0f / juce::MathConstants<float>::pi); break;
                    case 1: wet = juce::jlimit (-1.0f, 1.0f, driven); break;
                    case 2: wet = std::tanh (driven); break;
                    case 3: wet = std::tanh (driven * 1.5f) * 0.8f; break;
                    case 4: wet = std::tanh (driven * 3.0f); wet = wet * wet * wet; break;
                    default:
                    {
                        constexpr float levels = 24.0f;
                        wet = std::round (juce::jlimit (-1.0f, 1.0f, driven) * levels) / levels;
                        break;
                    }
                }
                data[sample] = dry + (wet * outputCompensation - dry) * mix;
            }
        }
    }

    if (read (chorusEnabled, 0.0f) >= 0.5f)
    {
        chorus.setRate (juce::jlimit (0.05f, 8.0f, read (chorusRate, 0.25f)));
        chorus.setDepth (juce::jlimit (0.0f, 1.0f, read (chorusDepth, 0.3f)));
        chorus.setCentreDelay (7.0f);
        chorus.setFeedback (0.0f);
        chorus.setMix (juce::jlimit (0.0f, 1.0f, read (chorusMix, 0.25f)));
        auto block = juce::dsp::AudioBlock<float> (buffer).getSubBlock (0, static_cast<size_t> (samples));
        chorus.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    if (read (phaserEnabled, 0.0f) >= 0.5f)
    {
        phaser.setRate (juce::jlimit (0.05f, 8.0f, read (phaserRate, 0.3f)));
        phaser.setDepth (juce::jlimit (0.0f, 1.0f, read (phaserDepth, 0.5f)));
        phaser.setCentreFrequency (juce::jlimit (80.0f, 8000.0f, 900.0f));
        phaser.setFeedback (juce::jlimit (-0.9f, 0.9f, read (phaserFeedback, 0.2f)));
        phaser.setMix (juce::jlimit (0.0f, 1.0f, read (phaserMix, 0.3f)));
        auto block = juce::dsp::AudioBlock<float> (buffer).getSubBlock (0, static_cast<size_t> (samples));
        phaser.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    if (read (flangerEnabled, 0.0f) >= 0.5f)
    {
        flanger.setRate (juce::jlimit (0.05f, 8.0f, read (flangerRate, 0.2f)));
        flanger.setDepth (juce::jlimit (0.0f, 1.0f, read (flangerDepth, 0.7f)));
        flanger.setCentreDelay (3.0f);
        flanger.setFeedback (juce::jlimit (-0.9f, 0.9f, read (flangerFeedback, 0.4f)));
        flanger.setMix (juce::jlimit (0.0f, 1.0f, read (flangerMix, 0.3f)));
        auto block = juce::dsp::AudioBlock<float> (buffer).getSubBlock (0, static_cast<size_t> (samples));
        flanger.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    if (read (delayEnabled, 0.0f) >= 0.5f)
    {
        delayMixSmoother.setTargetValue (juce::jlimit (0.0f, 1.0f, read (delayMix, 0.25f)));
        delayTimeSmoother.setTargetValue (juce::jlimit (1.0f, 1900.0f, read (delayTime, 375.0f)));
        const auto feedback = juce::jlimit (0.0f, 0.85f, read (delayFeedback, 0.35f));
        for (int sample = 0; sample < samples; ++sample)
        {
            const auto delaySamples = juce::jlimit (1.0f, static_cast<float> (delayLine.getMaximumDelayInSamples()),
                                                     delayTimeSmoother.getNextValue() * static_cast<float> (sampleRate / 1000.0));
            delayLine.setDelay (delaySamples);
            const auto mix = delayMixSmoother.getNextValue();
            std::array<float, 2> input {};
            std::array<float, 2> delayed {};
            for (int channel = 0; channel < channels; ++channel)
            {
                input[static_cast<size_t> (channel)] = buffer.getSample (channel, sample);
                delayed[static_cast<size_t> (channel)] = delayLine.popSample (channel);
            }
            for (int channel = 0; channel < channels; ++channel)
            {
                const auto index = static_cast<size_t> (channel);
                delayLine.pushSample (channel, input[index] + delayed[index] * feedback);
                buffer.setSample (channel, sample, input[index] + (delayed[index] - input[index]) * mix);
            }
        }
    }

    if (read (reverbEnabled, 0.0f) >= 0.5f)
    {
        juce::Reverb::Parameters parameters;
        parameters.roomSize = juce::jlimit (0.05f, 0.95f, read (reverbSize, 0.5f));
        parameters.damping = juce::jlimit (0.0f, 1.0f, read (reverbDamping, 0.5f));
        parameters.wetLevel = juce::jlimit (0.0f, 1.0f, read (reverbWet, 0.2f));
        parameters.dryLevel = 1.0f - parameters.wetLevel;
        parameters.width = juce::jlimit (0.0f, 1.0f, read (reverbWidth, 1.0f));
        parameters.freezeMode = 0.0f;
        reverb.setParameters (parameters);
        if (channels == 2)
            reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), samples);
        else
            reverb.processMono (buffer.getWritePointer (0), samples);
    }

    if (read (equalizerEnabled, 0.0f) >= 0.5f)
    {
        for (size_t band = 0; band < equalizer.size(); ++band)
        {
            const auto frequency = juce::jlimit (20.0f, static_cast<float> (sampleRate * 0.45), read (equalizerFrequency[band], 1000.0f));
            const auto gain = juce::jlimit (-18.0f, 18.0f, read (equalizerGain[band], 0.0f));
            const auto q = juce::jlimit (0.2f, (band == 0 || band == 3) ? 1.0f : 10.0f,
                                         read (equalizerQ[band], 0.707f));
            if (band == 0)
                equalizer[band].setShelf (sampleRate, frequency, gain, q, false);
            else if (band == 3)
                equalizer[band].setShelf (sampleRate, frequency, gain, q, true);
            else
                equalizer[band].setPeak (sampleRate, frequency, gain, q);
        }

        for (int sample = 0; sample < samples; ++sample)
            for (int channel = 0; channel < channels; ++channel)
            {
                auto value = buffer.getSample (channel, sample);
                for (auto& band : equalizer)
                    value = band.process (channel, value);
                buffer.setSample (channel, sample, value);
            }
    }

    if (read (stereoEnabled, 0.0f) >= 0.5f && channels == 2)
    {
        const auto width = juce::jlimit (0.0f, 2.0f, read (stereoWidth, 1.0f));
        const auto balance = juce::jlimit (-1.0f, 1.0f, read (stereoBalance, 0.0f));
        const auto leftGain = balance > 0.0f ? 1.0f - balance : 1.0f;
        const auto rightGain = balance < 0.0f ? 1.0f + balance : 1.0f;
        const auto cutoff = juce::jlimit (30.0f, 400.0f, read (stereoBassCutoff, 120.0f));
        const auto lowpassCoefficient = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * cutoff / static_cast<float> (sampleRate));
        const auto monoBass = read (stereoMonoBass, 1.0f) >= 0.5f;
        for (int sample = 0; sample < samples; ++sample)
        {
            const auto left = buffer.getSample (0, sample);
            const auto right = buffer.getSample (1, sample);
            const auto mid = 0.5f * (left + right);
            auto side = 0.5f * (left - right);
            if (monoBass)
            {
                stereoSideLowpass[0] += lowpassCoefficient * (side - stereoSideLowpass[0]);
                side -= stereoSideLowpass[0];
            }
            buffer.setSample (0, sample, (mid + side * width) * leftGain);
            buffer.setSample (1, sample, (mid - side * width) * rightGain);
        }
    }

    if (read (filterEffectEnabled, 0.0f) >= 0.5f)
    {
        const auto type = juce::jlimit (0, 2, juce::roundToInt (read (filterEffectType, 0.0f)));
        using Filter = juce::dsp::StateVariableTPTFilter<float>;
        if (type != lastFilterEffectType)
        {
            filterEffect.setType (type == 1 ? Filter::Type::bandpass : (type == 2 ? Filter::Type::highpass : Filter::Type::lowpass));
            lastFilterEffectType = type;
        }
        filterEffect.setResonance (juce::jlimit (0.1f, 1.4f, read (filterEffectResonance, 0.707f)));
        const auto baseCutoff = juce::jlimit (20.0f, 20000.0f, read (filterEffectCutoff, 1000.0f));
        const auto rate = juce::jlimit (0.05f, 20.0f, read (filterEffectRate, 0.5f));
        const auto amount = juce::jlimit (0.0f, 4.0f, read (filterEffectAmount, 0.0f));
        const auto mix = juce::jlimit (0.0f, 1.0f, read (filterEffectMix, 0.5f));
        for (int sample = 0; sample < samples; ++sample)
        {
            const auto modulation = std::sin (filterEffectPhase * juce::MathConstants<double>::twoPi) * amount;
            filterEffectPhase += rate / sampleRate;
            if (filterEffectPhase >= 1.0)
                filterEffectPhase -= 1.0;
            filterEffect.setCutoffFrequency (juce::jlimit (20.0f, static_cast<float> (sampleRate * 0.45),
                                                            baseCutoff * std::exp2 (static_cast<float> (modulation))));
            for (int channel = 0; channel < channels; ++channel)
            {
                const auto dry = buffer.getSample (channel, sample);
                const auto wet = filterEffect.processSample (channel, dry);
                buffer.setSample (channel, sample, dry + (wet - dry) * mix);
            }
        }
    }

    if (read (compressorEnabled, 0.0f) >= 0.5f)
    {
        compressor.setThreshold (juce::jlimit (-60.0f, 0.0f, read (compressorThreshold, -18.0f)));
        compressor.setRatio (juce::jlimit (1.0f, 20.0f, read (compressorRatio, 4.0f)));
        compressor.setAttack (juce::jlimit (0.1f, 100.0f, read (compressorAttack, 10.0f)));
        compressor.setRelease (juce::jlimit (5.0f, 1000.0f, read (compressorRelease, 120.0f)));
        const auto gain = juce::Decibels::decibelsToGain (juce::jlimit (0.0f, 24.0f, read (compressorMakeup, 0.0f)));
        const auto mix = juce::jlimit (0.0f, 1.0f, read (compressorMix, 1.0f));
        for (int sample = 0; sample < samples; ++sample)
            for (int channel = 0; channel < channels; ++channel)
            {
                const auto dry = buffer.getSample (channel, sample);
                const auto wet = compressor.processSample (channel, dry) * gain;
                buffer.setSample (channel, sample, dry + (wet - dry) * mix);
            }
    }
}
}
