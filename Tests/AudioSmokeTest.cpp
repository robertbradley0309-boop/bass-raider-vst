#include "PluginProcessor.h"
#include "ParameterIDs.h"

#include <array>
#include <cmath>
#include <iostream>

namespace
{
bool setParameter (BassRaider::AudioProcessor& processor, const juce::String& id, float value)
{
    auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (processor.parameters.getParameter (id));
    if (parameter == nullptr)
        return false;

    parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
    return true;
}

bool renderAndCheck (BassRaider::AudioProcessor& processor, juce::MidiBuffer midi,
                     const juce::String& label)
{
    juce::AudioBuffer<float> audio (2, 512);
    audio.clear();
    processor.processBlock (audio, midi);

    auto peak = 0.0f;
    for (int channel = 0; channel < audio.getNumChannels(); ++channel)
        for (int sample = 0; sample < audio.getNumSamples(); ++sample)
        {
            const auto value = audio.getSample (channel, sample);
            if (! std::isfinite (value))
            {
                std::cerr << label << ": non-finite audio sample\n";
                return false;
            }
            peak = juce::jmax (peak, std::abs (value));
        }

    if (peak < 1.0e-5f)
    {
        std::cerr << label << ": no audible output (peak " << peak << ")\n";
        return false;
    }

    std::cout << label << ": peak " << peak << '\n';
    return true;
}

bool exerciseVoiceMode (int mode)
{
    BassRaider::AudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    if (! setParameter (processor, BassRaider::ParameterIDs::voiceMode, static_cast<float> (mode))
        || ! setParameter (processor, BassRaider::ParameterIDs::polyphony, 2.0f)
        || ! setParameter (processor, BassRaider::ParameterIDs::portamento, 1.0f)
        || ! setParameter (processor, BassRaider::ParameterIDs::glideTime, 0.08f)
        || ! setParameter (processor, BassRaider::ParameterIDs::filter2Enabled, 1.0f)
        || ! setParameter (processor, BassRaider::ParameterIDs::filterEnvelopeAmount, 1.5f))
        return false;

    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
    midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 24);
    midi.addEvent (juce::MidiMessage::noteOn (1, 43, 0.8f), 96);
    midi.addEvent (juce::MidiMessage::pitchWheel (1, 10000), 128);
    midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 100), 160);
    midi.addEvent (juce::MidiMessage::channelPressureChange (1, 96), 192);
    midi.addEvent (juce::MidiMessage::aftertouchChange (1, 43, 110), 224);

    if (! renderAndCheck (processor, midi, "voice mode " + juce::String (mode)))
        return false;

    for (int routing = 0; routing < 4; ++routing)
    {
        if (! setParameter (processor, BassRaider::ParameterIDs::filterRouting, static_cast<float> (routing)))
            return false;
        juce::MidiBuffer sustainAndNotesOff;
        sustainAndNotesOff.addEvent (juce::MidiMessage::noteOff (1, 43), 0);
        sustainAndNotesOff.addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), 32);
        sustainAndNotesOff.addEvent (juce::MidiMessage::noteOff (1, 36), 64);
        if (! renderAndCheck (processor, sustainAndNotesOff,
                             "filter route " + juce::String (routing) + " / voice mode " + juce::String (mode)))
            return false;
    }

    juce::MemoryBlock savedState;
    processor.getStateInformation (savedState);
    BassRaider::AudioProcessor restored;
    restored.setStateInformation (savedState.getData(), static_cast<int> (savedState.getSize()));
    const auto* restoredRouting = restored.parameters.getRawParameterValue (BassRaider::ParameterIDs::filterRouting);
    if (restoredRouting == nullptr || juce::roundToInt (restoredRouting->load()) != 3)
    {
        std::cerr << "Filter routing did not survive state restore\n";
        return false;
    }

    processor.releaseResources();
    restored.releaseResources();
    return true;
}

bool modulationChangesAudio()
{
    BassRaider::AudioProcessor baseline;
    BassRaider::AudioProcessor modulated;
    baseline.prepareToPlay (48000.0, 512);
    modulated.prepareToPlay (48000.0, 512);

    if (! setParameter (modulated, BassRaider::ParameterIDs::lfo (0, "rate"), 5.0f)
        || ! setParameter (modulated, BassRaider::ParameterIDs::modulation (0, "enabled"), 1.0f)
        || ! setParameter (modulated, BassRaider::ParameterIDs::modulation (0, "source"), 0.0f)
        || ! setParameter (modulated, BassRaider::ParameterIDs::modulation (0, "destination"), 1.0f)
        || ! setParameter (modulated, BassRaider::ParameterIDs::modulation (0, "amount"), 1.0f))
        return false;

    juce::AudioBuffer<float> baselineAudio (2, 512);
    juce::AudioBuffer<float> modulatedAudio (2, 512);
    baselineAudio.clear();
    modulatedAudio.clear();
    juce::MidiBuffer baselineMidi;
    juce::MidiBuffer modulatedMidi;
    baselineMidi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.9f), 0);
    modulatedMidi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.9f), 0);
    baseline.processBlock (baselineAudio, baselineMidi);
    modulated.processBlock (modulatedAudio, modulatedMidi);

    auto difference = 0.0f;
    for (int channel = 0; channel < 2; ++channel)
        for (int sample = 0; sample < 512; ++sample)
            difference = juce::jmax (difference, std::abs (baselineAudio.getSample (channel, sample)
                                                            - modulatedAudio.getSample (channel, sample)));

    if (difference < 1.0e-5f)
    {
        std::cerr << "LFO modulation did not change oscillator pitch\n";
        return false;
    }
    std::cout << "LFO modulation changed audio (max difference " << difference << ")\n";
    return true;
}

bool effectsChangeAndProcessAudio()
{
    BassRaider::AudioProcessor baseline;
    BassRaider::AudioProcessor effected;
    setParameter (effected, BassRaider::ParameterIDs::effect ("distortion", "enabled"), 1.0f);
    setParameter (effected, BassRaider::ParameterIDs::effect ("distortion", "type"), 2.0f);
    setParameter (effected, BassRaider::ParameterIDs::effect ("distortion", "drive"), 30.0f);
    setParameter (effected, BassRaider::ParameterIDs::effect ("distortion", "mix"), 1.0f);
    baseline.prepareToPlay (48000.0, 512);
    effected.prepareToPlay (48000.0, 512);

    juce::AudioBuffer<float> dryAudio (2, 512);
    juce::AudioBuffer<float> wetAudio (2, 512);
    dryAudio.clear();
    wetAudio.clear();
    juce::MidiBuffer dryMidi;
    juce::MidiBuffer wetMidi;
    dryMidi.addEvent (juce::MidiMessage::noteOn (1, 40, 0.9f), 0);
    wetMidi.addEvent (juce::MidiMessage::noteOn (1, 40, 0.9f), 0);
    baseline.processBlock (dryAudio, dryMidi);
    effected.processBlock (wetAudio, wetMidi);

    auto difference = 0.0f;
    for (int channel = 0; channel < 2; ++channel)
        for (int sample = 0; sample < 512; ++sample)
            difference = juce::jmax (difference, std::abs (dryAudio.getSample (channel, sample)
                                                            - wetAudio.getSample (channel, sample)));
    if (difference < 1.0e-5f)
    {
        std::cerr << "Distortion did not change rendered audio\n";
        return false;
    }

    if (! setParameter (effected, BassRaider::ParameterIDs::effect ("chorus", "enabled"), 1.0f)
        || ! setParameter (effected, BassRaider::ParameterIDs::effect ("delay", "enabled"), 1.0f)
        || ! setParameter (effected, BassRaider::ParameterIDs::effect ("reverb", "enabled"), 1.0f)
        || ! setParameter (effected, BassRaider::ParameterIDs::effect ("phaser", "enabled"), 1.0f)
        || ! setParameter (effected, BassRaider::ParameterIDs::effect ("flanger", "enabled"), 1.0f)
        || ! setParameter (effected, BassRaider::ParameterIDs::effect ("compressor", "enabled"), 1.0f)
        || ! setParameter (effected, BassRaider::ParameterIDs::effect ("eq", "enabled"), 1.0f)
        || ! setParameter (effected, BassRaider::ParameterIDs::effect ("stereo", "enabled"), 1.0f)
        || ! setParameter (effected, BassRaider::ParameterIDs::effect ("filter", "enabled"), 1.0f)
        || ! setParameter (effected, BassRaider::ParameterIDs::effect ("filter", "amount"), 1.0f))
        return false;

    juce::AudioBuffer<float> chainAudio (2, 512);
    chainAudio.clear();
    juce::MidiBuffer noMidi;
    effected.processBlock (chainAudio, noMidi);
    auto peak = 0.0f;
    for (int channel = 0; channel < 2; ++channel)
        for (int sample = 0; sample < 512; ++sample)
        {
            const auto value = chainAudio.getSample (channel, sample);
            if (! std::isfinite (value))
            {
                std::cerr << "Effect chain produced a non-finite sample\n";
                return false;
            }
            peak = juce::jmax (peak, std::abs (value));
        }
    if (peak < 1.0e-6f)
    {
        std::cerr << "Enabled effect chain produced no audio\n";
        return false;
    }

    std::cout << "Distortion changed audio and the full effect rack processed cleanly\n";
    return true;
}
}

int main()
{
    for (int mode = 0; mode < 4; ++mode)
        if (! exerciseVoiceMode (mode))
            return 1;

    if (! modulationChangesAudio())
        return 1;

    if (! effectsChangeAndProcessAudio())
        return 1;

    std::cout << "Audio smoke tests passed\n";
    return 0;
}
