#pragma once

#include "Voice.h"

#include <array>
#include <atomic>
#include <cstdint>

namespace BassRaider
{
class VoiceManager final : public juce::Synthesiser
{
public:
    explicit VoiceManager (juce::AudioProcessorValueTreeState& state);

    void noteOn (int midiChannel, int midiNoteNumber, float velocity) override;
    void noteOff (int midiChannel, int midiNoteNumber, float velocity, bool allowTailOff) override;
    void allNotesOff (int midiChannel, bool allowTailOff) override;
    void handlePitchWheel (int midiChannel, int wheelValue) override;
    void handleController (int midiChannel, int controllerNumber, int controllerValue) override;
    void handleAftertouch (int midiChannel, int midiNoteNumber, int aftertouchValue) override;
    void handleChannelPressure (int midiChannel, int channelPressureValue) override;

protected:
    juce::SynthesiserVoice* findFreeVoice (juce::SynthesiserSound* soundToPlay,
                                           int midiChannel,
                                           int midiNoteNumber,
                                           bool stealIfNoneAvailable) const override;
    juce::SynthesiserVoice* findVoiceToSteal (juce::SynthesiserSound* soundToPlay,
                                              int midiChannel,
                                              int midiNoteNumber) const override;

private:
    enum class Mode { poly, mono, legato, unison };

    struct HeldNote
    {
        int channel = 0;
        int note = -1;
        float velocity = 0.0f;
        uint64_t order = 0;
    };

    static float read (const std::atomic<float>* parameter, float fallback) noexcept;
    Mode getMode() const noexcept;
    bool usesMonoVoice() const noexcept;
    bool retriggersOnLegato() const noexcept;
    bool anyMonoSustainPedalDown() const noexcept;
    void syncMode();
    int findTopHeldNote() const noexcept;
    void addHeldNote (int channel, int note, float velocity) noexcept;
    uint64_t removeHeldNote (int channel, int note) noexcept;
    SynthVoice* getMonoVoice() const noexcept;

    std::atomic<float>* modeParameter = nullptr;
    std::atomic<float>* polyphonyParameter = nullptr;
    std::array<HeldNote, 128> heldNotes {};
    std::array<bool, 16> monoSustainPedals {};
    uint64_t nextNoteOrder = 1;
    Mode lastMode = Mode::poly;
};
}
