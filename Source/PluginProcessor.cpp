#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ParameterIDs.h"

#include <algorithm>

namespace BassRaider
{
namespace
{
const juce::StringArray waveformNames { "Sine", "Triangle", "Saw", "Square", "Pulse", "White Noise", "Supersaw" };
const juce::StringArray filterNames { "Low-pass", "Band-pass", "High-pass" };
const juce::StringArray filterRoutingNames { "Filter 1", "Filter 2", "Serial 1 > 2", "Parallel" };
const juce::StringArray voiceModeNames { "Poly", "Mono", "Legato", "Unison (mono)" };

juce::ParameterID parameterID (const juce::String& id)
{
    return { id, 1 };
}
}

AudioProcessor::AudioProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "BASS_RAIDER_PARAMETERS", createParameterLayout()),
      synthesiser (parameters)
{
    for (int i = 0; i < 32; ++i)
        synthesiser.addVoice (new SynthVoice (parameters));

    synthesiser.addSound (new SynthSound());
    synthesiser.setNoteStealingEnabled (true);
    masterGainDb = parameters.getRawParameterValue (ParameterIDs::masterGain);
}

juce::AudioProcessorValueTreeState::ParameterLayout AudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        parameterID (ParameterIDs::masterGain), "Master Level",
        juce::NormalisableRange<float> { -24.0f, 6.0f, 0.01f }, -6.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        parameterID (ParameterIDs::masterTune), "Master Tune",
        juce::NormalisableRange<float> { -100.0f, 100.0f, 0.01f }, 0.0f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        parameterID (ParameterIDs::voiceMode), "Voice Mode", voiceModeNames, 0));
    layout.add (std::make_unique<juce::AudioParameterInt> (
        parameterID (ParameterIDs::polyphony), "Polyphony", 1, 32, 32));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        parameterID (ParameterIDs::portamento), "Portamento", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        parameterID (ParameterIDs::glideTime), "Glide Time",
        juce::NormalisableRange<float> { 0.001f, 2.0f, 0.001f, 0.35f }, 0.08f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        parameterID (ParameterIDs::velocitySensitivity), "Velocity Sensitivity",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.75f));

    for (int i = 0; i < 4; ++i)
    {
        const auto id = [i] (const juce::String& suffix) { return ParameterIDs::oscillator (i, suffix); };
        const auto number = juce::String (i + 1);
        layout.add (std::make_unique<juce::AudioParameterBool> (parameterID (id ("enabled")), "Osc " + number + " On", i == 0));
        layout.add (std::make_unique<juce::AudioParameterChoice> (parameterID (id ("waveform")), "Osc " + number + " Waveform", waveformNames, i == 0 ? 2 : 0));
        layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (id ("level")), "Osc " + number + " Level", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, i == 0 ? 0.8f : 0.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (id ("pan")), "Osc " + number + " Pan", juce::NormalisableRange<float> { -1.0f, 1.0f, 0.001f }, 0.0f));
        layout.add (std::make_unique<juce::AudioParameterInt> (parameterID (id ("octave")), "Osc " + number + " Octave", -4, 4, 0));
        layout.add (std::make_unique<juce::AudioParameterInt> (parameterID (id ("semitone")), "Osc " + number + " Semitone", -12, 12, 0));
        layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (id ("fine")), "Osc " + number + " Fine", juce::NormalisableRange<float> { -100.0f, 100.0f, 0.1f }, 0.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (id ("phase")), "Osc " + number + " Phase", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (id ("pulseWidth")), "Osc " + number + " Pulse Width", juce::NormalisableRange<float> { 0.05f, 0.95f, 0.001f }, 0.5f));
        layout.add (std::make_unique<juce::AudioParameterInt> (parameterID (id ("unison")), "Osc " + number + " Unison", 1, 7, 1));
        layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (id ("detune")), "Osc " + number + " Detune", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f }, 12.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (id ("spread")), "Osc " + number + " Spread", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.5f));
    }

    layout.add (std::make_unique<juce::AudioParameterBool> (parameterID (ParameterIDs::filterEnabled), "Filter On", true));
    layout.add (std::make_unique<juce::AudioParameterChoice> (parameterID (ParameterIDs::filterType), "Filter Type", filterNames, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        parameterID (ParameterIDs::filterCutoff), "Filter Cutoff",
        juce::NormalisableRange<float> { 20.0f, 20000.0f, 0.01f, 0.25f }, 12000.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        parameterID (ParameterIDs::filterResonance), "Filter Resonance",
        juce::NormalisableRange<float> { 0.1f, 1.4f, 0.001f }, 0.707f));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        parameterID (ParameterIDs::filter2Enabled), "Filter 2 On", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        parameterID (ParameterIDs::filter2Type), "Filter 2 Type", filterNames, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        parameterID (ParameterIDs::filter2Cutoff), "Filter 2 Cutoff",
        juce::NormalisableRange<float> { 20.0f, 20000.0f, 0.01f, 0.25f }, 12000.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        parameterID (ParameterIDs::filter2Resonance), "Filter 2 Resonance",
        juce::NormalisableRange<float> { 0.1f, 1.4f, 0.001f }, 0.707f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        parameterID (ParameterIDs::filterRouting), "Filter Routing", filterRoutingNames, 0));

    layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (ParameterIDs::filterEnvelopeAttack), "Filter Env Attack", juce::NormalisableRange<float> { 0.001f, 10.0f, 0.001f, 0.35f }, 0.01f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (ParameterIDs::filterEnvelopeDecay), "Filter Env Decay", juce::NormalisableRange<float> { 0.001f, 10.0f, 0.001f, 0.35f }, 0.2f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (ParameterIDs::filterEnvelopeSustain), "Filter Env Sustain", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (ParameterIDs::filterEnvelopeRelease), "Filter Env Release", juce::NormalisableRange<float> { 0.005f, 15.0f, 0.001f, 0.35f }, 0.3f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (ParameterIDs::filterEnvelopeAmount), "Filter Env Amount", juce::NormalisableRange<float> { -4.0f, 4.0f, 0.001f }, 0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (ParameterIDs::ampAttack), "Amp Attack", juce::NormalisableRange<float> { 0.001f, 10.0f, 0.001f, 0.35f }, 0.005f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (ParameterIDs::ampDecay), "Amp Decay", juce::NormalisableRange<float> { 0.001f, 10.0f, 0.001f, 0.35f }, 0.15f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (ParameterIDs::ampSustain), "Amp Sustain", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.8f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (ParameterIDs::ampRelease), "Amp Release", juce::NormalisableRange<float> { 0.005f, 15.0f, 0.001f, 0.35f }, 0.25f));

    return layout;
}

void AudioProcessor::prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock)
{
    synthesiser.setCurrentPlaybackSampleRate (sampleRate);
    masterGain.reset (sampleRate, 0.02);
    const auto initialGain = masterGainDb != nullptr ? juce::Decibels::decibelsToGain (masterGainDb->load()) : 0.5f;
    masterGain.setCurrentAndTargetValue (initialGain);
    juce::ignoreUnused (maximumExpectedSamplesPerBlock);
}

void AudioProcessor::releaseResources()
{
    synthesiser.allNotesOff (0, false);
}

bool AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

void AudioProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    audio.clear();
    synthesiser.renderNextBlock (audio, midi, 0, audio.getNumSamples());

    const auto targetGain = masterGainDb != nullptr
        ? juce::Decibels::decibelsToGain (masterGainDb->load (std::memory_order_relaxed))
        : 0.5f;
    masterGain.setTargetValue (targetGain);

    for (int sample = 0; sample < audio.getNumSamples(); ++sample)
    {
        const auto gain = masterGain.getNextValue();
        for (int channel = 0; channel < audio.getNumChannels(); ++channel)
            audio.getWritePointer (channel)[sample] *= gain;
    }
}

void AudioProcessor::processBlock (juce::AudioBuffer<double>& audio, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    audio.clear();
}

juce::AudioProcessorEditor* AudioProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void AudioProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    if (const auto state = parameters.copyState(); auto xml = state.createXml())
        copyXmlToBinary (*xml, destination);
}

void AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
    }
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BassRaider::AudioProcessor();
}
