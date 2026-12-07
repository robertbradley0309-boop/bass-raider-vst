#pragma once

#include <juce_core/juce_core.h>

namespace BassRaider
{
class LFO final
{
public:
    void setSampleRate (double newSampleRate) noexcept;
    void reset (double phaseOffset, float initialRandom) noexcept;
    float nextSample (float rateHz, int waveform) noexcept;

private:
    double sampleRate = 44100.0;
    double phase = 0.0;
    float heldRandom = 0.0f;
    juce::Random random;
};
}
