#include "LFO.h"

#include <cmath>

namespace BassRaider
{
void LFO::setSampleRate (double newSampleRate) noexcept
{
    sampleRate = juce::jmax (1.0, newSampleRate);
}

void LFO::reset (double phaseOffset, float initialRandom) noexcept
{
    phase = phaseOffset - std::floor (phaseOffset);
    heldRandom = juce::jlimit (-1.0f, 1.0f, initialRandom);
}

float LFO::nextSample (float rateHz, int waveform) noexcept
{
    float result = 0.0f;
    switch (waveform)
    {
        case 0: result = std::sin (phase * juce::MathConstants<double>::twoPi); break;
        case 1: result = static_cast<float> (1.0 - 4.0 * std::abs (phase - 0.5)); break;
        case 2: result = static_cast<float> (2.0 * phase - 1.0); break;
        case 3: result = static_cast<float> (1.0 - 2.0 * phase); break;
        case 4: result = phase < 0.5 ? 1.0f : -1.0f; break;
        default: result = heldRandom; break;
    }

    phase += juce::jlimit (0.0f, 40.0f, rateHz) / sampleRate;
    if (phase >= 1.0)
    {
        phase -= std::floor (phase);
        heldRandom = random.nextFloat() * 2.0f - 1.0f;
    }
    return result;
}
}
