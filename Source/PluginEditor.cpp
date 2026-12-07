#include "PluginEditor.h"
#include "ParameterIDs.h"

namespace BassRaider
{
namespace
{
const auto background = juce::Colour::fromRGB (247, 246, 243);
const auto panelColour = juce::Colours::white;
const auto orange = juce::Colour::fromRGB (255, 111, 30);
const auto ink = juce::Colour::fromRGB (31, 30, 28);
const auto secondaryInk = juce::Colour::fromRGB (113, 109, 103);
const auto border = juce::Colour::fromRGB (230, 227, 222);

juce::String oscId (int index, const juce::String& parameter)
{
    return ParameterIDs::oscillator (index, parameter);
}
}

ParameterSlider::ParameterSlider (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& label)
{
    addAndMakeVisible (labelComponent);
    labelComponent.setText (label, juce::dontSendNotification);
    labelComponent.setJustificationType (juce::Justification::centred);
    labelComponent.setColour (juce::Label::textColourId, secondaryInk);
    labelComponent.setFont (juce::Font (12.0f, juce::Font::bold));

    addAndMakeVisible (slider);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
    slider.setColour (juce::Slider::rotarySliderFillColourId, orange);
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, border);
    slider.setColour (juce::Slider::thumbColourId, orange);
    slider.setColour (juce::Slider::textBoxTextColourId, ink);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, panelColour);
    slider.setColour (juce::Slider::textBoxOutlineColourId, border);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
}

void ParameterSlider::resized()
{
    auto bounds = getLocalBounds();
    labelComponent.setBounds (bounds.removeFromTop (19));
    slider.setBounds (bounds);
}

ParameterCombo::ParameterCombo (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& label)
{
    addAndMakeVisible (labelComponent);
    labelComponent.setText (label, juce::dontSendNotification);
    labelComponent.setJustificationType (juce::Justification::centredLeft);
    labelComponent.setColour (juce::Label::textColourId, secondaryInk);
    labelComponent.setFont (juce::Font (12.0f, juce::Font::bold));

    addAndMakeVisible (combo);
    combo.setColour (juce::ComboBox::backgroundColourId, panelColour);
    combo.setColour (juce::ComboBox::outlineColourId, border);
    combo.setColour (juce::ComboBox::textColourId, ink);
    combo.setColour (juce::ComboBox::arrowColourId, orange);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, id, combo);
}

void ParameterCombo::resized()
{
    auto bounds = getLocalBounds();
    labelComponent.setBounds (bounds.removeFromTop (18));
    combo.setBounds (bounds.removeFromTop (28));
}

ParameterToggle::ParameterToggle (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& label)
{
    addAndMakeVisible (toggle);
    toggle.setButtonText (label);
    toggle.setColour (juce::ToggleButton::textColourId, ink);
    toggle.setColour (juce::ToggleButton::tickColourId, orange);
    toggle.setColour (juce::ToggleButton::tickDisabledColourId, border);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, id, toggle);
}

void ParameterToggle::resized()
{
    toggle.setBounds (getLocalBounds());
}

OscillatorPanel::OscillatorPanel (juce::AudioProcessorValueTreeState& state, int oscillatorIndex)
    : index (oscillatorIndex),
      enabled (state, oscId (oscillatorIndex, "enabled"), "ON"),
      waveform (state, oscId (oscillatorIndex, "waveform"), "WAVEFORM")
{
    title.setText ("OSC " + juce::String (index + 1), juce::dontSendNotification);
    title.setColour (juce::Label::textColourId, ink);
    title.setFont (juce::Font (17.0f, juce::Font::bold));
    addAndMakeVisible (title);
    addAndMakeVisible (enabled);
    addAndMakeVisible (waveform);

    const std::array<std::pair<const char*, const char*>, 10> parametersToShow {{
        { "level", "LEVEL" }, { "pan", "PAN" }, { "octave", "OCT" },
        { "semitone", "SEMI" }, { "fine", "FINE" }, { "unison", "VOICES" },
        { "detune", "DETUNE" }, { "spread", "SPREAD" }, { "phase", "PHASE" },
        { "pulseWidth", "PULSE" }
    }};

    for (const auto& item : parametersToShow)
    {
        auto control = std::make_unique<ParameterSlider> (state, oscId (index, item.first), item.second);
        addAndMakeVisible (*control);
        controls.push_back (std::move (control));
    }
}

void OscillatorPanel::paint (juce::Graphics& graphics)
{
    auto bounds = getLocalBounds().toFloat();
    graphics.setColour (panelColour);
    graphics.fillRoundedRectangle (bounds, 9.0f);
    graphics.setColour (border);
    graphics.drawRoundedRectangle (bounds.reduced (0.5f), 9.0f, 1.0f);
    graphics.setColour (orange);
    graphics.fillRoundedRectangle (bounds.removeFromTop (4.0f), 2.0f);
}

void OscillatorPanel::resized()
{
    auto bounds = getLocalBounds().reduced (12, 9);
    auto header = bounds.removeFromTop (28);
    title.setBounds (header.removeFromLeft (90));
    enabled.setBounds (header.removeFromRight (70));
    waveform.setBounds (bounds.removeFromTop (50));
    bounds.removeFromTop (3);

    constexpr int columns = 3;
    const auto cellWidth = bounds.getWidth() / columns;
    constexpr int cellHeight = 73;
    for (size_t i = 0; i < controls.size(); ++i)
    {
        const auto row = static_cast<int> (i / columns);
        const auto column = static_cast<int> (i % columns);
        controls[i]->setBounds (bounds.getX() + column * cellWidth,
                                bounds.getY() + row * cellHeight,
                                cellWidth, cellHeight);
    }
}

PluginEditor::PluginEditor (AudioProcessor& processor)
    : juce::AudioProcessorEditor (processor),
      audioProcessor (processor),
      filterEnabled (processor.parameters, ParameterIDs::filterEnabled, "FILTER"),
      filterType (processor.parameters, ParameterIDs::filterType, "TYPE"),
      filterCutoff (processor.parameters, ParameterIDs::filterCutoff, "CUTOFF"),
      filterResonance (processor.parameters, ParameterIDs::filterResonance, "RESONANCE"),
      ampAttack (processor.parameters, ParameterIDs::ampAttack, "ATTACK"),
      ampDecay (processor.parameters, ParameterIDs::ampDecay, "DECAY"),
      ampSustain (processor.parameters, ParameterIDs::ampSustain, "SUSTAIN"),
      ampRelease (processor.parameters, ParameterIDs::ampRelease, "RELEASE"),
      masterLevel (processor.parameters, ParameterIDs::masterGain, "MASTER"),
      masterTune (processor.parameters, ParameterIDs::masterTune, "TUNE"),
      velocitySensitivity (processor.parameters, ParameterIDs::velocitySensitivity, "VELOCITY"),
      voiceMode (processor.parameters, ParameterIDs::voiceMode, "VOICE MODE"),
      polyphony (processor.parameters, ParameterIDs::polyphony, "VOICES"),
      portamento (processor.parameters, ParameterIDs::portamento, "PORTAMENTO"),
      glideTime (processor.parameters, ParameterIDs::glideTime, "GLIDE")
{
    setResizable (true, true);
    setResizeLimits (1280, 900, 1800, 1300);
    setSize (1280, 900);

    productName.setText ("BASS RAIDER", juce::dontSendNotification);
    productName.setColour (juce::Label::textColourId, ink);
    productName.setFont (juce::Font (31.0f, juce::Font::bold));
    addAndMakeVisible (productName);

    descriptor.setText ("UK GARAGE  /  BASSLINE  /  RAVE", juce::dontSendNotification);
    descriptor.setColour (juce::Label::textColourId, secondaryInk);
    descriptor.setFont (juce::Font (13.0f, juce::Font::bold));
    addAndMakeVisible (descriptor);

    for (int i = 0; i < static_cast<int> (oscillatorPanels.size()); ++i)
    {
        oscillatorPanels[static_cast<size_t> (i)] = std::make_unique<OscillatorPanel> (processor.parameters, i);
        addAndMakeVisible (*oscillatorPanels[static_cast<size_t> (i)]);
    }

    addAndMakeVisible (filterEnabled);
    addAndMakeVisible (filterType);
    addAndMakeVisible (filterCutoff);
    addAndMakeVisible (filterResonance);
    addAndMakeVisible (ampAttack);
    addAndMakeVisible (ampDecay);
    addAndMakeVisible (ampSustain);
    addAndMakeVisible (ampRelease);
    addAndMakeVisible (masterLevel);
    addAndMakeVisible (masterTune);
    addAndMakeVisible (velocitySensitivity);
    addAndMakeVisible (voiceMode);
    addAndMakeVisible (polyphony);
    addAndMakeVisible (portamento);
    addAndMakeVisible (glideTime);
}

void PluginEditor::paint (juce::Graphics& graphics)
{
    graphics.fillAll (background);
    graphics.setColour (panelColour);
    graphics.fillRect (getLocalBounds().removeFromTop (72));
    graphics.setColour (orange);
    graphics.fillRect (0, 0, 9, 72);
    graphics.setColour (border);
    graphics.drawHorizontalLine (71, 0.0f, static_cast<float> (getWidth()));

    auto filterBounds = getLocalBounds().withTrimmedTop (482).withWidth (335).reduced (0, 0).toFloat();
    auto envelopeBounds = getLocalBounds().withTrimmedTop (482).withTrimmedLeft (350).withWidth (580).toFloat();
    auto masterBounds = getLocalBounds().withTrimmedTop (482).withTrimmedLeft (950).toFloat();

    for (const auto& area : { filterBounds, envelopeBounds, masterBounds })
    {
        graphics.setColour (panelColour);
        graphics.fillRoundedRectangle (area, 9.0f);
        graphics.setColour (border);
        graphics.drawRoundedRectangle (area.reduced (0.5f), 9.0f, 1.0f);
    }

    graphics.setColour (orange);
    graphics.setFont (juce::Font (13.0f, juce::Font::bold));
    graphics.drawText ("FILTER", 24, 496, 180, 20, juce::Justification::left);
    graphics.drawText ("AMP ENVELOPE", 370, 496, 200, 20, juce::Justification::left);
    graphics.drawText ("VOICE", 970, 496, 120, 20, juce::Justification::left);
}

void PluginEditor::resized()
{
    auto bounds = getLocalBounds();
    auto header = bounds.removeFromTop (72);
    productName.setBounds (22, 12, 260, 38);
    descriptor.setBounds (286, 20, 300, 28);

    bounds.reduce (18, 16);
    auto oscillatorRow = bounds.removeFromTop (390);
    const auto panelGap = 12;
    const auto panelWidth = (oscillatorRow.getWidth() - panelGap * 3) / 4;
    for (int i = 0; i < static_cast<int> (oscillatorPanels.size()); ++i)
        oscillatorPanels[static_cast<size_t> (i)]->setBounds (oscillatorRow.getX() + i * (panelWidth + panelGap), oscillatorRow.getY(), panelWidth, oscillatorRow.getHeight());

    bounds.removeFromTop (12);
    auto lower = bounds;
    const auto filterWidth = 330;
    const auto envelopeWidth = 580;
    auto filter = lower.removeFromLeft (filterWidth);
    auto gap = lower.removeFromLeft (16);
    juce::ignoreUnused (gap);
    auto envelope = lower.removeFromLeft (envelopeWidth);
    auto master = lower;

    filterEnabled.setBounds (filter.getX() + 14, filter.getY() + 36, 100, 26);
    filterType.setBounds (filter.getX() + 14, filter.getY() + 68, filter.getWidth() - 28, 50);
    filterCutoff.setBounds (filter.getX() + 18, filter.getY() + 126, 136, 102);
    filterResonance.setBounds (filter.getX() + 165, filter.getY() + 126, 136, 102);

    const std::array<ParameterSlider*, 4> envControls { &ampAttack, &ampDecay, &ampSustain, &ampRelease };
    const auto envWidth = (envelope.getWidth() - 32) / 4;
    for (int i = 0; i < static_cast<int> (envControls.size()); ++i)
        envControls[static_cast<size_t> (i)]->setBounds (envelope.getX() + 14 + i * envWidth, envelope.getY() + 88, envWidth, 118);

    voiceMode.setBounds (master.getX() + 12, master.getY() + 34, 136, 52);
    polyphony.setBounds (master.getX() + 156, master.getY() + 29, master.getWidth() - 168, 92);

    const std::array<ParameterSlider*, 3> masterControls { &masterLevel, &masterTune, &velocitySensitivity };
    const auto masterControlWidth = (master.getWidth() - 32) / 3;
    for (int i = 0; i < static_cast<int> (masterControls.size()); ++i)
        masterControls[static_cast<size_t> (i)]->setBounds (master.getX() + 12 + i * masterControlWidth,
                                                           master.getY() + 132, masterControlWidth, 118);

    portamento.setBounds (master.getX() + 12, master.getY() + 266, 140, 30);
    glideTime.setBounds (master.getX() + 150, master.getY() + 254, master.getWidth() - 162, 118);
}
}
