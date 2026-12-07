#include "VoiceManager.h"
#include "../ParameterIDs.h"

#include <algorithm>

namespace BassRaider
{
VoiceManager::VoiceManager (juce::AudioProcessorValueTreeState& state)
{
    modeParameter = state.getRawParameterValue (ParameterIDs::voiceMode);
    polyphonyParameter = state.getRawParameterValue (ParameterIDs::polyphony);
}

float VoiceManager::read (const std::atomic<float>* parameter, float fallback) noexcept
{
    return parameter != nullptr ? parameter->load (std::memory_order_relaxed) : fallback;
}

VoiceManager::Mode VoiceManager::getMode() const noexcept
{
    switch (juce::roundToInt (read (modeParameter, 0.0f)))
    {
        case 1: return Mode::mono;
        case 2: return Mode::legato;
        case 3: return Mode::unison;
        default: return Mode::poly;
    }
}

bool VoiceManager::usesMonoVoice() const noexcept
{
    return getMode() != Mode::poly;
}

bool VoiceManager::retriggersOnLegato() const noexcept
{
    const auto mode = getMode();
    return mode == Mode::mono || mode == Mode::unison;
}

void VoiceManager::syncMode()
{
    const auto mode = getMode();
    if (mode == lastMode)
        return;

    juce::Synthesiser::allNotesOff (0, false);
    heldNotes.fill ({});
    monoSustainPedals.fill (false);
    lastMode = mode;
}

bool VoiceManager::anyMonoSustainPedalDown() const noexcept
{
    return std::any_of (monoSustainPedals.begin(), monoSustainPedals.end(), [] (bool isDown) { return isDown; });
}

int VoiceManager::findTopHeldNote() const noexcept
{
    auto top = -1;
    for (size_t i = 0; i < heldNotes.size(); ++i)
        if (heldNotes[i].note >= 0
            && (top < 0 || heldNotes[i].order > heldNotes[static_cast<size_t> (top)].order))
            top = static_cast<int> (i);
    return top;
}

void VoiceManager::addHeldNote (int channel, int note, float velocity) noexcept
{
    auto freeSlot = -1;
    auto oldestSlot = 0;
    for (size_t i = 0; i < heldNotes.size(); ++i)
    {
        if (heldNotes[i].note < 0)
        {
            freeSlot = static_cast<int> (i);
            break;
        }
        if (heldNotes[i].order < heldNotes[static_cast<size_t> (oldestSlot)].order)
            oldestSlot = static_cast<int> (i);
    }

    auto& slot = heldNotes[static_cast<size_t> (freeSlot >= 0 ? freeSlot : oldestSlot)];
    slot.channel = channel;
    slot.note = note;
    slot.velocity = velocity;
    slot.order = nextNoteOrder++;
}

uint64_t VoiceManager::removeHeldNote (int channel, int note) noexcept
{
    auto matchingSlot = -1;
    for (size_t i = 0; i < heldNotes.size(); ++i)
        if (heldNotes[i].note == note && heldNotes[i].channel == channel
            && (matchingSlot < 0 || heldNotes[i].order > heldNotes[static_cast<size_t> (matchingSlot)].order))
            matchingSlot = static_cast<int> (i);

    if (matchingSlot < 0)
        return 0;

    auto& slot = heldNotes[static_cast<size_t> (matchingSlot)];
    const auto removedOrder = slot.order;
    slot = {};
    return removedOrder;
}

SynthVoice* VoiceManager::getMonoVoice() const noexcept
{
    return voices.isEmpty() ? nullptr : dynamic_cast<SynthVoice*> (voices.getUnchecked (0));
}

void VoiceManager::noteOn (int midiChannel, int midiNoteNumber, float velocity)
{
    const juce::ScopedLock scopedLock (lock);
    syncMode();

    if (! usesMonoVoice())
    {
        juce::Synthesiser::noteOn (midiChannel, midiNoteNumber, velocity);
        return;
    }

    const auto hadHeldNotes = findTopHeldNote() >= 0;
    auto* voice = getMonoVoice();
    const auto voiceWasActive = voice != nullptr && voice->isVoiceActive();
    addHeldNote (midiChannel, midiNoteNumber, velocity);

    if (voice == nullptr || sounds.isEmpty())
        return;

    if (! voiceWasActive)
    {
        juce::Synthesiser::noteOn (midiChannel, midiNoteNumber, velocity);
        voice->setSustainPedalDown (anyMonoSustainPedalDown());
        return;
    }

    if (! hadHeldNotes)
    {
        startVoice (voice, sounds.getUnchecked (0), midiChannel, midiNoteNumber, velocity);
        voice->setSustainPedalDown (anyMonoSustainPedalDown());
        return;
    }

    voice->continueNote (midiNoteNumber, velocity, retriggersOnLegato());
    voice->setKeyDown (true);
}

void VoiceManager::noteOff (int midiChannel, int midiNoteNumber, float velocity, bool allowTailOff)
{
    const juce::ScopedLock scopedLock (lock);
    syncMode();

    if (! usesMonoVoice())
    {
        juce::Synthesiser::noteOff (midiChannel, midiNoteNumber, velocity, allowTailOff);
        return;
    }

    const auto oldTop = findTopHeldNote();
    const auto oldTopOrder = oldTop >= 0 ? heldNotes[static_cast<size_t> (oldTop)].order : 0;
    const auto removedOrder = removeHeldNote (midiChannel, midiNoteNumber);
    if (removedOrder == 0)
        return;

    auto* voice = getMonoVoice();
    if (voice == nullptr || ! voice->isVoiceActive())
        return;

    const auto top = findTopHeldNote();
    voice->setKeyDown (top >= 0);
    if (removedOrder != oldTopOrder)
        return;

    if (top >= 0)
    {
        const auto& note = heldNotes[static_cast<size_t> (top)];
        voice->continueNote (note.note, note.velocity, retriggersOnLegato());
        return;
    }

    const auto sustainDown = anyMonoSustainPedalDown();
    voice->setSustainPedalDown (sustainDown);
    if (! sustainDown)
        stopVoice (voice, velocity, allowTailOff);
}

void VoiceManager::allNotesOff (int midiChannel, bool allowTailOff)
{
    const juce::ScopedLock scopedLock (lock);
    for (auto& held : heldNotes)
        if (midiChannel <= 0 || held.channel == midiChannel)
            held = {};

    if (midiChannel <= 0)
        monoSustainPedals.fill (false);
    else if (midiChannel <= 16)
        monoSustainPedals[static_cast<size_t> (midiChannel - 1)] = false;

    juce::Synthesiser::allNotesOff (midiChannel, allowTailOff);

    if (usesMonoVoice())
        if (auto* voice = getMonoVoice(); voice != nullptr && voice->isVoiceActive())
        {
            const auto top = findTopHeldNote();
            const auto sustainDown = anyMonoSustainPedalDown();
            voice->setKeyDown (top >= 0);
            voice->setSustainPedalDown (sustainDown);
            if (top >= 0)
            {
                const auto& note = heldNotes[static_cast<size_t> (top)];
                voice->continueNote (note.note, note.velocity, retriggersOnLegato());
            }
            else if (! sustainDown)
            {
                stopVoice (voice, 1.0f, true);
            }
        }
}

void VoiceManager::handlePitchWheel (int midiChannel, int wheelValue)
{
    const juce::ScopedLock scopedLock (lock);
    if (! usesMonoVoice())
    {
        juce::Synthesiser::handlePitchWheel (midiChannel, wheelValue);
        return;
    }

    if (auto* voice = getMonoVoice(); voice != nullptr && voice->isVoiceActive())
        voice->pitchWheelMoved (wheelValue);
}

void VoiceManager::handleController (int midiChannel, int controllerNumber, int controllerValue)
{
    const juce::ScopedLock scopedLock (lock);
    if (! usesMonoVoice())
    {
        juce::Synthesiser::handleController (midiChannel, controllerNumber, controllerValue);
        return;
    }

    if (controllerNumber == 64)
    {
        if (midiChannel >= 1 && midiChannel <= 16)
            monoSustainPedals[static_cast<size_t> (midiChannel - 1)] = controllerValue >= 64;

        if (auto* voice = getMonoVoice(); voice != nullptr && voice->isVoiceActive())
        {
            const auto sustainDown = anyMonoSustainPedalDown();
            voice->setSustainPedalDown (sustainDown);
            if (! sustainDown && ! voice->isKeyDown())
                stopVoice (voice, 1.0f, true);
        }
        return;
    }

    if (! usesMonoVoice())
    {
        juce::Synthesiser::handleController (midiChannel, controllerNumber, controllerValue);
        return;
    }

    if (auto* voice = getMonoVoice(); voice != nullptr && voice->isVoiceActive())
        voice->controllerMoved (controllerNumber, controllerValue);
}

void VoiceManager::handleAftertouch (int midiChannel, int midiNoteNumber, int aftertouchValue)
{
    const juce::ScopedLock scopedLock (lock);
    if (! usesMonoVoice())
    {
        juce::Synthesiser::handleAftertouch (midiChannel, midiNoteNumber, aftertouchValue);
        return;
    }

    const auto top = findTopHeldNote();
    if (top >= 0 && heldNotes[static_cast<size_t> (top)].note == midiNoteNumber)
        if (auto* voice = getMonoVoice(); voice != nullptr && voice->isVoiceActive())
            voice->aftertouchChanged (aftertouchValue);
}

void VoiceManager::handleChannelPressure (int midiChannel, int channelPressureValue)
{
    const juce::ScopedLock scopedLock (lock);
    if (! usesMonoVoice())
    {
        juce::Synthesiser::handleChannelPressure (midiChannel, channelPressureValue);
        return;
    }

    if (auto* voice = getMonoVoice(); voice != nullptr && voice->isVoiceActive())
        voice->channelPressureChanged (channelPressureValue);
}

juce::SynthesiserVoice* VoiceManager::findFreeVoice (juce::SynthesiserSound* soundToPlay, int midiChannel,
                                                      int midiNoteNumber, bool stealIfNoneAvailable) const
{
    const auto voiceLimit = usesMonoVoice() ? 1 : juce::jlimit (1, voices.size(), juce::roundToInt (read (polyphonyParameter, 32.0f)));
    for (int i = 0; i < voiceLimit; ++i)
    {
        auto* voice = voices.getUnchecked (i);
        if (! voice->isVoiceActive() && voice->canPlaySound (soundToPlay))
            return voice;
    }

    return stealIfNoneAvailable ? findVoiceToSteal (soundToPlay, midiChannel, midiNoteNumber) : nullptr;
}

juce::SynthesiserVoice* VoiceManager::findVoiceToSteal (juce::SynthesiserSound* soundToPlay, int, int) const
{
    const auto voiceLimit = usesMonoVoice() ? 1 : juce::jlimit (1, voices.size(), juce::roundToInt (read (polyphonyParameter, 32.0f)));
    juce::SynthesiserVoice* oldestReleased = nullptr;
    juce::SynthesiserVoice* oldestActive = nullptr;

    for (int i = 0; i < voiceLimit; ++i)
    {
        auto* voice = voices.getUnchecked (i);
        if (! voice->canPlaySound (soundToPlay))
            continue;

        if (voice->isPlayingButReleased())
        {
            if (oldestReleased == nullptr || voice->wasStartedBefore (*oldestReleased))
                oldestReleased = voice;
        }
        else if (oldestActive == nullptr || voice->wasStartedBefore (*oldestActive))
        {
            oldestActive = voice;
        }
    }

    return oldestReleased != nullptr ? oldestReleased : oldestActive;
}
}
