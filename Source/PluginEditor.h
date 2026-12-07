#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <memory>
#include <vector>

#include "PluginProcessor.h"

namespace BassRaider
{
class ParameterSlider final : public juce::Component
{
public:
    ParameterSlider (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& label);
    void resized() override;

private:
    juce::Label labelComponent;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class ParameterCombo final : public juce::Component
{
public:
    ParameterCombo (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& label);
    void resized() override;

private:
    juce::Label labelComponent;
    juce::ComboBox combo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

class ParameterToggle final : public juce::Component
{
public:
    ParameterToggle (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& label);
    void resized() override;

private:
    juce::ToggleButton toggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

class OscillatorPanel final : public juce::Component
{
public:
    OscillatorPanel (juce::AudioProcessorValueTreeState& state, int oscillatorIndex);
    void paint (juce::Graphics& graphics) override;
    void resized() override;

private:
    int index = 0;
    juce::Label title;
    ParameterToggle enabled;
    ParameterCombo waveform;
    std::vector<std::unique_ptr<ParameterSlider>> controls;
};

class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (AudioProcessor& processor);
    void paint (juce::Graphics& graphics) override;
    void resized() override;

private:
    AudioProcessor& audioProcessor;
    juce::Label productName;
    juce::Label descriptor;
    std::array<std::unique_ptr<OscillatorPanel>, 4> oscillatorPanels;
    ParameterToggle filterEnabled;
    ParameterCombo filterType;
    ParameterSlider filterCutoff;
    ParameterSlider filterResonance;
    ParameterToggle filter2Enabled;
    ParameterCombo filter2Type;
    ParameterSlider filter2Cutoff;
    ParameterSlider filter2Resonance;
    ParameterCombo filterRouting;
    ParameterSlider ampAttack;
    ParameterSlider ampDecay;
    ParameterSlider ampSustain;
    ParameterSlider ampRelease;
    ParameterSlider filterAttack;
    ParameterSlider filterDecay;
    ParameterSlider filterSustain;
    ParameterSlider filterRelease;
    ParameterSlider filterEnvAmount;
    ParameterSlider masterLevel;
    ParameterSlider masterTune;
    ParameterSlider velocitySensitivity;
    ParameterCombo voiceMode;
    ParameterSlider polyphony;
    ParameterToggle portamento;
    ParameterSlider glideTime;
};
}
