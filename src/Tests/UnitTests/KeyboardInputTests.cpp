/*
  ==============================================================================

    KeyboardInputTests.cpp
    Created: 3 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <vector>

#include "Keyboard/KeyboardInput.h"

//==============================================================================

namespace
{
    constexpr double sampleRate = 44100.0;
    constexpr int blockSize = 512;

    /** Every message in `midi`, in order. */
    std::vector<juce::MidiMessage> messagesIn(const juce::MidiBuffer& midi)
    {
        std::vector<juce::MidiMessage> messages;

        for (const auto metadata : midi)
            messages.push_back(metadata.getMessage());

        return messages;
    }
}

//==============================================================================

/**
    Covers what reaches the engine from the strip and what the strip is told is sounding.

    Deliberately not covered: where in the block a queued message lands, which the collector decides
    from wall-clock time and is not this class's arithmetic.
*/
class KeyboardInputTests  : public juce::UnitTest
{
public:
    KeyboardInputTests() : juce::UnitTest("KeyboardInput", "Core") {}

    void runTest() override
    {
        beginTest("a queued note reaches the block");
        {
            KeyboardInput input;
            input.prepare(sampleRate);
            input.noteOn(60, 0.5f);

            juce::MidiBuffer midi;
            input.processBlock(midi, blockSize);

            const auto messages = messagesIn(midi);
            expectEquals((int) messages.size(), 1);

            if (messages.size() == 1)
            {
                expect(messages[0].isNoteOn());
                expectEquals(messages[0].getNoteNumber(), 60);
                expectEquals(messages[0].getChannel(), KeyboardInput::midiChannel);
                expectEquals((int) messages[0].getVelocity(), 64);
            }
        }

        beginTest("a host note lights its key");
        {
            KeyboardInput input;
            input.prepare(sampleRate);

            juce::MidiBuffer noteOnBlock;
            noteOnBlock.addEvent(juce::MidiMessage::noteOn(5, 48, (juce::uint8) 100), 0);
            input.processBlock(noteOnBlock, blockSize);
            expect(input.isNoteOn(48));

            juce::MidiBuffer noteOffBlock;
            noteOffBlock.addEvent(juce::MidiMessage::noteOff(5, 48), 0);
            input.processBlock(noteOffBlock, blockSize);
            expect(! input.isNoteOn(48));
        }

        beginTest("velocity zero still sounds");
        {
            KeyboardInput input;
            input.prepare(sampleRate);
            input.noteOn(60, 0.0f);

            juce::MidiBuffer midi;
            input.processBlock(midi, blockSize);

            const auto messages = messagesIn(midi);
            expectEquals((int) messages.size(), 1);

            if (messages.size() == 1)
            {
                expect(messages[0].isNoteOn());
                expectEquals((int) messages[0].getVelocity(), 1);
            }
        }

        beginTest("releaseAll releases only its own notes");
        {
            KeyboardInput input;
            input.prepare(sampleRate);
            input.noteOn(60, 1.0f);

            juce::MidiBuffer first;
            first.addEvent(juce::MidiMessage::noteOn(1, 62, (juce::uint8) 100), 0);
            input.processBlock(first, blockSize);

            input.releaseAll();

            juce::MidiBuffer second;
            input.processBlock(second, blockSize);

            bool released60 = false;
            bool released62 = false;

            for (const auto& message : messagesIn(second))
            {
                if (message.isNoteOff())
                {
                    released60 = released60 || message.getNoteNumber() == 60;
                    released62 = released62 || message.getNoteNumber() == 62;
                }
            }

            expect(released60);
            expect(! released62);
        }
    }
};

static KeyboardInputTests keyboardInputTests;
