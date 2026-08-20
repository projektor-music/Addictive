/*
  ==============================================================================

    OvertoneEngineVoiceTests.cpp
    Created: 20 Aug 2026
    Author:  projektor-music

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Util/Constants.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Holds noteOff() to releasing exactly one voice.

    Until 2026-08-20 noteOff() cleared isActive on every slot whose midiNote matched, while
    noteOn() never checked whether a pitch was already sounding. Two overlapping note-ons on one
    pitch -- trivially drawn in a piano roll and entirely legal MIDI -- therefore left two voices
    sounding, and the first note-off silenced both.

    This is the only possible guard on that. Ableton, the DAW used for manual testing here, does
    not send a second note-on for a pitch without an intervening note-off, so neither the defect
    nor a future regression of it is reachable by hands-on play.

    Everything is driven through processBlock() with a constructed juce::MidiBuffer rather than by
    calling noteOn()/noteOff() directly, because the dispatch inside processBlock() is the path a
    host actually takes; testing the methods alone would prove the voice bookkeeping while proving
    nothing about what reaches it.

    How the voice count is observed: the engine exposes no voice inspection, so each case renders a
    reference engine in lockstep with the engine under test and compares the two outputs sample by
    sample. Voices started at the same sample on the same pitch are identical to each other -- same
    parameter snapshot, same retune, same recurrence -- so N sounding voices produce exactly N times
    the reference. "Neither released", "one released" and "both released" are therefore
    distinguishable as scale factors of 2, 1 and 0, with no test-only accessor added to the engine.
*/
class OvertoneEngineVoiceTests : public juce::UnitTest
{
public:
    OvertoneEngineVoiceTests() : juce::UnitTest("OvertoneEngine voice allocation", "Generate") {}

    void runTest() override
    {
        beginTest("one note-off releases one of two voices stacked on a pitch");
        {
            AddictiveAudioProcessor processor;
            OvertoneEngine stacked(processor.getParameterRegistry());
            OvertoneEngine reference(processor.getParameterRegistry());
            prepare(stacked);
            prepare(reference);

            // Both note-ons land on the same sample, which is what makes the two stacked voices
            // identical to the reference's single voice rather than merely similar to it.
            juce::AudioBuffer<float> stackedBlock, referenceBlock;
            render(stacked, stackedBlock, midiWith({ noteOn(60), noteOn(60) }));
            render(reference, referenceBlock, midiWith({ noteOn(60) }));

            expect(peak(referenceBlock) > 0.0f,
                   "The reference voice rendered silence, so nothing below compares anything");
            expect(matches(stackedBlock, referenceBlock, 2.0f),
                   "Two note-ons on one pitch did not produce two sounding voices");

            render(stacked, stackedBlock, midiWith({ noteOff(60) }));
            render(reference, referenceBlock, {});

            expect(peak(referenceBlock) > 0.0f, "The reference voice fell silent on its own");
            expect(matches(stackedBlock, referenceBlock, 1.0f),
                   "One note-off did not leave exactly one voice sounding");

            // The second note-off answers the second note-on, and the pitch goes quiet.
            render(stacked, stackedBlock, midiWith({ noteOff(60) }));
            expectEquals(peak(stackedBlock), 0.0f,
                         "A second note-off left the pitch still sounding");
        }

        beginTest("a note-off for a pitch with nothing sounding is a no-op");
        {
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry());
            OvertoneEngine reference(processor.getParameterRegistry());
            prepare(engine);
            prepare(reference);

            juce::AudioBuffer<float> engineBlock, referenceBlock;
            render(engine, engineBlock, midiWith({ noteOn(60), noteOn(64) }));
            render(reference, referenceBlock, midiWith({ noteOn(64) }));

            // Releasing 60 leaves its slot inactive while still carrying midiNote 60, which is
            // deliberate -- so the redundant note-off below is exactly the case that would expose
            // a lookup matching on pitch without also testing isActive.
            render(engine, engineBlock, midiWith({ noteOff(60) }));
            render(reference, referenceBlock, {});

            render(engine, engineBlock, midiWith({ noteOff(60) }));
            render(reference, referenceBlock, {});

            expect(peak(referenceBlock) > 0.0f, "The reference voice rendered silence");
            expect(matches(engineBlock, referenceBlock, 1.0f),
                   "A note-off for an already-released pitch disturbed another sounding voice");
        }

        beginTest("ordinary non-overlapping play is unaffected");
        {
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry());
            prepare(engine);

            juce::AudioBuffer<float> block;
            render(engine, block, midiWith({ noteOn(60) }));
            expect(peak(block) > 0.0f, "A single note-on rendered silence");

            // A note-off for a pitch that is not sounding must leave the sounding one alone.
            render(engine, block, midiWith({ noteOff(67) }));
            expect(peak(block) > 0.0f, "A note-off on an unrelated pitch silenced the voice");

            render(engine, block, midiWith({ noteOff(60) }));
            expectEquals(peak(block), 0.0f, "A note-off left its own voice sounding");

            render(engine, block, midiWith({ noteOn(60) }));
            expect(peak(block) > 0.0f, "The pitch could not be retriggered after its note-off");
        }
    }

private:
    static constexpr double sampleRate = 44100.0;
    static constexpr int blockSize = 512;

    static void prepare(OvertoneEngine& engine)
    {
        engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);
    }

    static juce::MidiMessage noteOn(int noteNumber)
    {
        return juce::MidiMessage::noteOn(1, noteNumber, 1.0f);
    }

    static juce::MidiMessage noteOff(int noteNumber)
    {
        return juce::MidiMessage::noteOff(1, noteNumber);
    }

    /** Every message at sample 0, in the order given -- MidiBuffer keeps insertion order there. */
    static juce::MidiBuffer midiWith(std::initializer_list<juce::MidiMessage> messages)
    {
        juce::MidiBuffer buffer;

        for (const auto& message : messages)
            buffer.addEvent(message, 0);

        return buffer;
    }

    /** Renders one block into `block`, sizing and clearing it first. `midi` is that block's input. */
    static void render(OvertoneEngine& engine,
                       juce::AudioBuffer<float>& block,
                       juce::MidiBuffer midi)
    {
        block.setSize(1, blockSize, false, false, true);
        block.clear();
        engine.processBlock(block, midi);
    }

    static float peak(const juce::AudioBuffer<float>& block)
    {
        return block.getMagnitude(0, block.getNumSamples());
    }

    /**
        Whether `block` is `scale` times `expected`, sample for sample.

        The tolerance is far wider than the expected error: voices stacked on one pitch step
        identical recurrences, and scaling a float by a small integer is exact, so a passing
        comparison is normally exact. The tolerance is only there so the test is not hostage to the
        summation order inside readSample().
    */
    static bool matches(const juce::AudioBuffer<float>& block,
                        const juce::AudioBuffer<float>& expected,
                        float scale)
    {
        const auto* actualSamples = block.getReadPointer(0);
        const auto* expectedSamples = expected.getReadPointer(0);

        for (int sample = 0; sample < block.getNumSamples(); ++sample)
        {
            const float target = expectedSamples[sample] * scale;

            if (std::abs(actualSamples[sample] - target) > 1.0e-4f * std::max(1.0f, std::abs(target)))
                return false;
        }

        return true;
    }
};

static OvertoneEngineVoiceTests overtoneEngineVoiceTests;
