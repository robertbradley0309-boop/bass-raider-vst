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
}

float EffectsProcessor::read (const RawParameter* parameter, float fallback) noexcept
{
    return parameter != nullptr ? parameter->load (std::memory_order_relaxed) : fallback;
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
    delayLine.prepare (spec);
    delayLine.setMaximumDelayInSamples (static_cast<int> (sampleRate * 2.0));
    reverb.setSampleRate (sampleRate);
    reverb.reset();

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
    delayLine.reset();
    reverb.reset();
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
}
}
