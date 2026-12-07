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
      synthesiser (parameters),
      effects (parameters)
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

    const juce::StringArray lfoWaveforms { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Sample & Hold" };
    for (int i = 0; i < 4; ++i)
    {
        const auto id = [i] (const juce::String& suffix) { return ParameterIDs::lfo (i, suffix); };
        const auto number = juce::String (i + 1);
        layout.add (std::make_unique<juce::AudioParameterChoice> (parameterID (id ("waveform")), "LFO " + number + " Waveform", lfoWaveforms, 0));
        layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (id ("rate")), "LFO " + number + " Rate", juce::NormalisableRange<float> { 0.05f, 20.0f, 0.001f, 0.35f }, 1.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (id ("phase")), "LFO " + number + " Phase", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (id ("amount")), "LFO " + number + " Amount", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 1.0f));
        layout.add (std::make_unique<juce::AudioParameterBool> (parameterID (id ("retrigger")), "LFO " + number + " Retrigger", true));
        layout.add (std::make_unique<juce::AudioParameterBool> (parameterID (id ("unipolar")), "LFO " + number + " Unipolar", false));
    }

    const juce::StringArray modulationSources { "LFO 1", "LFO 2", "LFO 3", "LFO 4", "Amp Envelope", "Filter Envelope", "Velocity", "Mod Wheel", "Aftertouch", "Note Number", "Random" };
    const juce::StringArray modulationDestinations { "None", "Osc 1 Pitch", "Osc 2 Pitch", "Osc 3 Pitch", "Osc 4 Pitch", "Osc 1 Level", "Osc 2 Level", "Osc 3 Level", "Osc 4 Level", "Osc 1 Pulse Width", "Osc 2 Pulse Width", "Osc 3 Pulse Width", "Osc 4 Pulse Width", "Filter 1 Cutoff", "Filter 2 Cutoff", "Filter 1 Resonance", "Filter 2 Resonance", "Stereo Pan" };
    for (int i = 0; i < 16; ++i)
    {
        const auto id = [i] (const juce::String& suffix) { return ParameterIDs::modulation (i, suffix); };
        const auto number = juce::String (i + 1);
        layout.add (std::make_unique<juce::AudioParameterBool> (parameterID (id ("enabled")), "Mod " + number + " On", false));
        layout.add (std::make_unique<juce::AudioParameterChoice> (parameterID (id ("source")), "Mod " + number + " Source", modulationSources, 0));
        layout.add (std::make_unique<juce::AudioParameterChoice> (parameterID (id ("destination")), "Mod " + number + " Destination", modulationDestinations, 0));
        layout.add (std::make_unique<juce::AudioParameterFloat> (parameterID (id ("amount")), "Mod " + number + " Amount", juce::NormalisableRange<float> { -1.0f, 1.0f, 0.001f }, 0.0f));
        layout.add (std::make_unique<juce::AudioParameterBool> (parameterID (id ("invert")), "Mod " + number + " Invert", false));
    }

    const auto effectId = [] (const juce::String& effect, const juce::String& parameter)
    {
        return parameterID (ParameterIDs::effect (effect, parameter));
    };
    const juce::StringArray distortionTypes { "Soft Clip", "Hard Clip", "Saturation", "Overdrive", "Fuzz", "Bitcrush" };
    layout.add (std::make_unique<juce::AudioParameterBool> (effectId ("distortion", "enabled"), "Distortion On", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (effectId ("distortion", "type"), "Distortion Type", distortionTypes, 2));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("distortion", "drive"), "Distortion Drive", juce::NormalisableRange<float> { 0.0f, 36.0f, 0.01f }, 6.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("distortion", "mix"), "Distortion Mix", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.5f));
    layout.add (std::make_unique<juce::AudioParameterBool> (effectId ("chorus", "enabled"), "Chorus On", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("chorus", "rate"), "Chorus Rate", juce::NormalisableRange<float> { 0.05f, 8.0f, 0.001f, 0.4f }, 0.25f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("chorus", "depth"), "Chorus Depth", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.3f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("chorus", "mix"), "Chorus Mix", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.25f));
    layout.add (std::make_unique<juce::AudioParameterBool> (effectId ("delay", "enabled"), "Delay On", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("delay", "timeMs"), "Delay Time", juce::NormalisableRange<float> { 1.0f, 1900.0f, 0.1f, 0.4f }, 375.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("delay", "feedback"), "Delay Feedback", juce::NormalisableRange<float> { 0.0f, 0.85f, 0.001f }, 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("delay", "mix"), "Delay Mix", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.25f));
    layout.add (std::make_unique<juce::AudioParameterBool> (effectId ("reverb", "enabled"), "Reverb On", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("reverb", "size"), "Reverb Size", juce::NormalisableRange<float> { 0.05f, 0.95f, 0.001f }, 0.5f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("reverb", "damping"), "Reverb Damping", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.5f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("reverb", "wet"), "Reverb Wet", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.2f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("reverb", "width"), "Reverb Width", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 1.0f));
    layout.add (std::make_unique<juce::AudioParameterBool> (effectId ("phaser", "enabled"), "Phaser On", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("phaser", "rate"), "Phaser Rate", juce::NormalisableRange<float> { 0.05f, 8.0f, 0.001f, 0.4f }, 0.3f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("phaser", "depth"), "Phaser Depth", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.5f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("phaser", "feedback"), "Phaser Feedback", juce::NormalisableRange<float> { -0.9f, 0.9f, 0.001f }, 0.2f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("phaser", "mix"), "Phaser Mix", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.3f));
    layout.add (std::make_unique<juce::AudioParameterBool> (effectId ("flanger", "enabled"), "Flanger On", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("flanger", "rate"), "Flanger Rate", juce::NormalisableRange<float> { 0.05f, 8.0f, 0.001f, 0.4f }, 0.2f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("flanger", "depth"), "Flanger Depth", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.7f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("flanger", "feedback"), "Flanger Feedback", juce::NormalisableRange<float> { -0.9f, 0.9f, 0.001f }, 0.4f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("flanger", "mix"), "Flanger Mix", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.3f));
    layout.add (std::make_unique<juce::AudioParameterBool> (effectId ("compressor", "enabled"), "Compressor On", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("compressor", "threshold"), "Compressor Threshold", juce::NormalisableRange<float> { -60.0f, 0.0f, 0.01f }, -18.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("compressor", "ratio"), "Compressor Ratio", juce::NormalisableRange<float> { 1.0f, 20.0f, 0.01f }, 4.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("compressor", "attack"), "Compressor Attack", juce::NormalisableRange<float> { 0.1f, 100.0f, 0.01f, 0.4f }, 10.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("compressor", "release"), "Compressor Release", juce::NormalisableRange<float> { 5.0f, 1000.0f, 0.01f, 0.4f }, 120.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("compressor", "makeup"), "Compressor Makeup", juce::NormalisableRange<float> { 0.0f, 24.0f, 0.01f }, 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("compressor", "mix"), "Compressor Mix", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 1.0f));

    layout.add (std::make_unique<juce::AudioParameterBool> (effectId ("eq", "enabled"), "EQ On", false));
    const std::array<juce::String, 4> eqBands { "lowShelf", "lowMid", "highMid", "highShelf" };
    const std::array<float, 4> eqFrequencies { 120.0f, 350.0f, 3000.0f, 10000.0f };
    for (size_t i = 0; i < eqBands.size(); ++i)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("eq", eqBands[i] + ".frequency"), eqBands[i] + " Frequency", juce::NormalisableRange<float> { 20.0f, 20000.0f, 0.1f, 0.25f }, eqFrequencies[i]));
        layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("eq", eqBands[i] + ".gain"), eqBands[i] + " Gain", juce::NormalisableRange<float> { -18.0f, 18.0f, 0.01f }, 0.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("eq", eqBands[i] + ".q"), eqBands[i] + " Q", juce::NormalisableRange<float> { 0.2f, 10.0f, 0.001f, 0.4f }, 0.707f));
    }

    layout.add (std::make_unique<juce::AudioParameterBool> (effectId ("stereo", "enabled"), "Stereo Width On", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("stereo", "width"), "Stereo Width", juce::NormalisableRange<float> { 0.0f, 2.0f, 0.001f }, 1.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("stereo", "balance"), "Stereo Balance", juce::NormalisableRange<float> { -1.0f, 1.0f, 0.001f }, 0.0f));
    layout.add (std::make_unique<juce::AudioParameterBool> (effectId ("stereo", "monoBass"), "Mono Low Frequencies", true));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("stereo", "bassCutoff"), "Mono Bass Cutoff", juce::NormalisableRange<float> { 30.0f, 400.0f, 0.1f, 0.4f }, 120.0f));

    const juce::StringArray effectFilterTypes { "Low-pass", "Band-pass", "High-pass" };
    layout.add (std::make_unique<juce::AudioParameterBool> (effectId ("filter", "enabled"), "Filter Effect On", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (effectId ("filter", "type"), "Filter Effect Type", effectFilterTypes, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("filter", "cutoff"), "Filter Effect Cutoff", juce::NormalisableRange<float> { 20.0f, 20000.0f, 0.1f, 0.25f }, 1000.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("filter", "resonance"), "Filter Effect Resonance", juce::NormalisableRange<float> { 0.1f, 1.4f, 0.001f }, 0.707f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("filter", "rate"), "Filter Effect Rate", juce::NormalisableRange<float> { 0.05f, 20.0f, 0.001f, 0.35f }, 0.5f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("filter", "amount"), "Filter Effect Amount", juce::NormalisableRange<float> { 0.0f, 4.0f, 0.001f }, 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (effectId ("filter", "mix"), "Filter Effect Mix", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.5f));

    return layout;
}

void AudioProcessor::prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock)
{
    synthesiser.setCurrentPlaybackSampleRate (sampleRate);
    masterGain.reset (sampleRate, 0.02);
    const auto initialGain = masterGainDb != nullptr ? juce::Decibels::decibelsToGain (masterGainDb->load()) : 0.5f;
    masterGain.setCurrentAndTargetValue (initialGain);
    effects.prepare (sampleRate, maximumExpectedSamplesPerBlock, getTotalNumOutputChannels());
}

void AudioProcessor::releaseResources()
{
    synthesiser.allNotesOff (0, false);
    effects.reset();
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
    effects.process (audio);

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
