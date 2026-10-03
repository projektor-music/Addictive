/*
  ==============================================================================

    KeyboardInput.cpp
    Created: 3 Oct 2026 12:24:20pm
    Author:  Projektor

  ==============================================================================
*/

#include "KeyboardInput.h"

//==============================================================================

namespace
{
    bool isValidNote(int note) noexcept
    {
        return note >= 0 && note < 128;
    }
}

//==============================================================================

void KeyboardInput::prepare(double sampleRate)
{
    collector.reset(sampleRate);
}

void KeyboardInput::noteOn(int note, float velocity)
{
    if (! isValidNote(note))
        return;

    queue(juce::MidiMessage::noteOn(midiChannel, note, juce::jmax(1.0f / 127.0f, velocity)));
    started.set((size_t) note);
}

void KeyboardInput::noteOff(int note)
{
    if (! isValidNote(note))
        return;

    queue(juce::MidiMessage::noteOff(midiChannel, note));
    started.reset((size_t) note);
}

void KeyboardInput::aftertouch(int note, float pressure)
{
    if (! isValidNote(note))
        return;

    queue(juce::MidiMessage::aftertouchChange(midiChannel, note,
                                              juce::jlimit(0, 127, juce::roundToInt(pressure * 127.0f))));
}

void KeyboardInput::releaseAll()
{
    for (int note = 0; note < 128; ++note)
        if (started.test((size_t) note))
            noteOff(note);
}

void KeyboardInput::processBlock(juce::MidiBuffer& midi, int numSamples)
{
    // The collector asserts on an empty block, which a host may still send.
    if (numSamples > 0)
        collector.removeNextBlockOfMessages(midi, numSamples);

    state.processNextMidiBuffer(midi, 0, numSamples, false);
}

bool KeyboardInput::isNoteOn(int note) const
{
    return isValidNote(note) && state.isNoteOnForChannels(0xffff, note);
}

void KeyboardInput::queue(juce::MidiMessage message)
{
    // The collector places a message in the block by this stamp, so it must be the time it was queued.
    message.setTimeStamp(juce::Time::getMillisecondCounterHiRes() * 0.001);
    collector.addMessageToQueue(message);
}
