/*
  ==============================================================================

    KeyboardInput.h
    Created: 3 Oct 2026 12:24:20pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <bitset>
#include <optional>

//==============================================================================

/**
    Merges the keyboard strip's notes into the processor's MIDI and tracks every sounding note.

    The message thread queues note-ons, note-offs and polyphonic aftertouch; processBlock() appends them
    to the host's buffer and then records every note in that buffer, so isNoteOn() answers for the
    strip, the computer keyboard and the host alike.

    Threading: prepare() on whatever thread calls prepareToPlay(); noteOn(), noteOff(), aftertouch() and
    releaseAll() on the message thread; processBlock() on the audio thread; isNoteOn() on any thread.
*/
class KeyboardInput
{
public:
    /** The channel every message this class creates is sent on. */
    static constexpr int midiChannel = 1;

    /** Stores the sample rate the queued messages are timed against; must run before processBlock(). */
    void prepare(double sampleRate);

    /** Queues a note-on; `velocity` is 0..1 and is raised to 1/127 so a note-on is never a note-off. */
    void noteOn(int note, float velocity);

    /** Queues a note-off for `note`. */
    void noteOff(int note);

    /** Queues polyphonic aftertouch for `note`; `pressure` is 0..1. */
    void aftertouch(int note, float pressure);

    /** Queues a note-off for every note this class queued a note-on for and has not released. */
    void releaseAll();

    /** Appends the queued messages to `midi`, then records every note-on and note-off in it. */
    void processBlock(juce::MidiBuffer& midi, int numSamples);

    /** Whether `note` is sounding on any channel, from any source. */
    [[nodiscard]] bool isNoteOn(int note) const;

    /** The semitone above the computer keyboard's base C that `character` plays, either case, or std::nullopt. */
    [[nodiscard]] static std::optional<int> qwertySemitone(juce::juce_wchar character) noexcept;

    /** `base` moved by `octaves` octaves, clamped to 0..120 so a whole layout stays inside MIDI. */
    [[nodiscard]] static int shiftQwertyBase(int base, int octaves) noexcept;

    /** The computer keyboard's starting base note, C3. */
    static constexpr int qwertyDefaultBase = 60;

    /** The velocity every computer-keyboard note is played at. */
    static constexpr float qwertyVelocity = 100.0f / 127.0f;

private:
    /** Queues `message` stamped with the current time. */
    void queue(juce::MidiMessage message);

    juce::MidiMessageCollector collector;
    juce::MidiKeyboardState state;

    // Notes this class started and has not released, so releaseAll() touches only its own. Message thread only.
    std::bitset<128> started;
};
