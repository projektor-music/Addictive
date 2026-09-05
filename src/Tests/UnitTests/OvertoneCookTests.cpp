/*
  ==============================================================================

    OvertoneCookTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Holds the split between the shared cook and the per-voice tail: which of the locked slot's three
    controls are computed once for every sounding voice, and which one is rolled per note.

    The split is not visible from outside the engine -- the cooked arrays are private and nothing
    reports them. So this suite works from two directions at once, and neither alone would be
    enough:

    - The three RULES are pure statics on the engine, and are tested as arithmetic. That is the same
      split tunedSemitoneOffset() already makes, and for the same reason: a rule inferred from
      rendered audio can only be checked where the audio happens to be sensitive to it.
    - The WIRING -- that the cook actually feeds note-on, and that a re-cook actually reaches a
      voice already sounding -- is tested through processBlock() with a constructed MidiBuffer,
      because that is the path a host takes and no accessor exists to shortcut it.

    One property is deliberately NOT claimed here. A phase change pushed into a voice that is
    already sounding does not move that voice's running harmonics: retuneHarmonics() rebuilds a
    running harmonic's state from its own current amplitude and angle rather than from note.phases,
    which is what stops a retune clicking. So "a phase change retunes sounding notes" is true of the
    call and inaudible in the output, and a case asserting otherwise would be asserting a bug.
    Harmonic count is what proves the push happens at all, because a volume change IS audible on
    the next sample.
*/
class OvertoneCookTests : public juce::UnitTest
{
public:
    OvertoneCookTests() : juce::UnitTest("OvertoneEngine cook", "Generate") {}

    void runTest() override
    {
        beginTest("a phase stays a 0..1 cycle fraction however it is offset");
        {
            // Values already in range come back bit-identical, not merely close. That is what keeps
            // a patch built before the locked slot existed rendering the samples it always did: at
            // the default phase of 0 the cook has to be a pure copy.
            expectEquals(OvertoneEngine::wrappedPhaseCycles(0.0f), 0.0f);
            expectEquals(OvertoneEngine::wrappedPhaseCycles(0.25f), 0.25f);
            expectEquals(OvertoneEngine::wrappedPhaseCycles(0.5f), 0.5f);

            expectEquals(OvertoneEngine::wrappedPhaseCycles(1.25f), 0.25f);
            expectEquals(OvertoneEngine::wrappedPhaseCycles(1.0f), 0.0f);

            // The negative half is what a symmetric roll produces, and it is the half a bare fmod()
            // gets wrong -- fmod(-0.25, 1.0) is -0.25, which is not a phase.
            expectEquals(OvertoneEngine::wrappedPhaseCycles(-0.25f), 0.75f);
            expectEquals(OvertoneEngine::wrappedPhaseCycles(-1.0f), 0.0f);
        }

        beginTest("harmonic count truncates by zeroing volume, from the count upwards");
        {
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 0, 64), 0.8f);
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 63, 64), 0.8f);
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 64, 64), 0.0f);
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 511, 64), 0.0f);

            // The two ends of the range. One keeps the fundamental alone; the maximum keeps
            // everything, which is the default and has to be an exact copy.
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 0, 1), 0.8f);
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, 1, 1), 0.0f);
            expectEquals(OvertoneEngine::cookedHarmonicVolume(0.8f, Constants::harmonicAmount - 1,
                                                              Constants::harmonicAmount), 0.8f);
        }

        beginTest("the randomization roll is symmetric around zero and vanishes at zero depth");
        {
            // Exactly 0 at zero depth, for every draw -- so a note starts exactly on the phase
            // setting rather than very near it, and a null-test baseline stays reproducible.
            expectEquals(OvertoneEngine::phaseRollCycles(0.0f, 0.0f), 0.0f);
            expectEquals(OvertoneEngine::phaseRollCycles(0.5f, 0.0f), 0.0f);
            expectEquals(OvertoneEngine::phaseRollCycles(1.0f, 0.0f), 0.0f);

            // Symmetric, which is the claim that matters musically: raising the depth widens the
            // spread without dragging the average start point off the phase setting.
            expectEquals(OvertoneEngine::phaseRollCycles(0.5f, 100.0f), 0.0f);
            expectEquals(OvertoneEngine::phaseRollCycles(0.0f, 100.0f), -0.5f);
            expectEquals(OvertoneEngine::phaseRollCycles(1.0f, 100.0f), 0.5f);

            // Half the depth is half the width, both ways.
            expectEquals(OvertoneEngine::phaseRollCycles(0.0f, 50.0f), -0.25f);
            expectEquals(OvertoneEngine::phaseRollCycles(1.0f, 50.0f), 0.25f);
        }

        beginTest("the phase parameter reaches the sound of a new note");
        {
            // One harmonic, so the whole output is one sine and half a cycle of offset is exactly a
            // sign flip. With every harmonic sounding the same offset rotates the waveform without
            // negating it -- equally true, and far harder to assert on.
            AddictiveAudioProcessor processor;

            poseParameter(processor, ParameterConfigs::basicsCountID, 1.0f);

            juce::AudioBuffer<float> upright, inverted;

            poseParameter(processor, ParameterConfigs::basicsPhaseID, 0.0f);
            renderOneNote(processor, upright);
            expect(peak(upright) > 0.0f, "The single-harmonic note rendered silence");

            poseParameter(processor, ParameterConfigs::basicsPhaseID, 180.0f);
            renderOneNote(processor, inverted);

            expect(matches(inverted, upright, -1.0f),
                   "Half a cycle of phase offset did not invert a single-harmonic note");
        }

        beginTest("with no randomization two identical note-ons sound identical");
        {
            // The determinism the null tests depend on. It is also what makes the next case's
            // difference attributable to the roll rather than to anything else in a note's start.
            AddictiveAudioProcessor processor;

            poseParameter(processor, ParameterConfigs::basicsRandomizeID, 0.0f);

            juce::AudioBuffer<float> first, second;
            renderTwoSuccessiveNotes(processor, first, second);

            expect(peak(first) > 0.0f, "The note rendered silence");
            expect(matches(second, first, 1.0f),
                   "Two note-ons at zero randomization did not sound identical");
        }

        beginTest("randomization makes two identical note-ons sound different");
        {
            AddictiveAudioProcessor processor;

            poseParameter(processor, ParameterConfigs::basicsRandomizeID, 100.0f);

            juce::AudioBuffer<float> first, second;
            renderTwoSuccessiveNotes(processor, first, second);

            expect(peak(first) > 0.0f, "The note rendered silence");
            expect(! matches(second, first, 1.0f),
                   "Full randomization left two note-ons identical");
        }

        beginTest("moving randomization does not disturb a note already sounding");
        {
            // A note has already rolled its value, and moving the control afterwards must not move
            // that note -- which is why randomize is not one of the cook's inputs.
            AddictiveAudioProcessor processor;

            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry());
            OvertoneEngine reference(processor.getParameterRegistry(), processor.getDomainStateRegistry());
            prepare(engine);
            prepare(reference);

            juce::AudioBuffer<float> engineBlock, referenceBlock;

            render(engine, engineBlock, midiWith({ noteOn(60) }));
            render(reference, referenceBlock, midiWith({ noteOn(60) }));

            // The reference's next block is rendered BEFORE the change and the engine's after it,
            // so the two agree only if the change reached neither.
            render(reference, referenceBlock, {});
            poseParameter(processor, ParameterConfigs::basicsRandomizeID, 100.0f);
            render(engine, engineBlock, {});

            expect(peak(referenceBlock) > 0.0f, "The reference rendered silence");
            expect(matches(engineBlock, referenceBlock, 1.0f),
                   "Moving randomization disturbed a note that had already rolled");
        }

        beginTest("moving harmonic count reaches a note already sounding");
        {
            // The other half of the same mechanism, and the one that proves a re-cook is pushed
            // into sounding voices at all: a volume change is audible on the very next sample,
            // where a phase change on a running harmonic deliberately is not.
            AddictiveAudioProcessor processor;

            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry());
            OvertoneEngine reference(processor.getParameterRegistry(), processor.getDomainStateRegistry());
            prepare(engine);
            prepare(reference);

            juce::AudioBuffer<float> engineBlock, referenceBlock;

            render(engine, engineBlock, midiWith({ noteOn(60) }));
            render(reference, referenceBlock, midiWith({ noteOn(60) }));

            render(reference, referenceBlock, {});
            poseParameter(processor, ParameterConfigs::basicsCountID, 1.0f);
            render(engine, engineBlock, {});

            expect(peak(referenceBlock) > 0.0f, "The reference rendered silence");
            expect(! matches(engineBlock, referenceBlock, 1.0f),
                   "Cutting the harmonic count left a sounding note unchanged");
        }
    }

private:
    static constexpr double sampleRate = 44100.0;
    static constexpr int blockSize = 512;

    static void prepare(OvertoneEngine& engine)
    {
        engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);
    }

    /**
        Renders one block containing a single note-on, on a freshly prepared engine.

        A new engine per call rather than a shared one, because what most cases here are about is
        what a note START does -- so each has to begin from the same state, including the same
        seeded random sequence.
    */
    static void renderOneNote(AddictiveAudioProcessor& processor, juce::AudioBuffer<float>& block)
    {
        OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry());
        prepare(engine);
        render(engine, block, midiWith({ noteOn(60) }));
    }

    /**
        Renders two note-ons on ONE engine, the second only once the first has fully released.

        One engine rather than two, which is what makes the comparison mean anything: the engine
        seeds its random generator when it is prepared, so two freshly prepared engines draw the
        same first value and would agree however randomization was set. Successive notes on one
        engine are the case a player actually produces.
    */
    static void renderTwoSuccessiveNotes(AddictiveAudioProcessor& processor,
                                         juce::AudioBuffer<float>& first,
                                         juce::AudioBuffer<float>& second)
    {
        OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry());
        prepare(engine);

        juce::AudioBuffer<float> scratch;

        render(engine, first, midiWith({ noteOn(60) }));
        render(engine, scratch, midiWith({ noteOff(60) }));
        renderBlocks(engine, releaseBlocks());
        render(engine, second, midiWith({ noteOn(60) }));
    }

    /**
        Blocks needed for a default-length release to finish, plus a margin.

        Derived from the parameter rather than hardcoded, so lengthening the default release does not
        silently turn the second note above into one stacked on the first's tail.
    */
    static int releaseBlocks()
    {
        const double samples = ParameterConfigs::ampEnvReleaseDefaultMs * sampleRate / 1000.0;
        return (int) std::ceil(samples / (double) blockSize) + 2;
    }

    /** Renders `count` empty blocks, discarding them. For running a release out. */
    static void renderBlocks(OvertoneEngine& engine, int count)
    {
        juce::AudioBuffer<float> scratch;

        for (int i = 0; i < count; ++i)
            render(engine, scratch, {});
    }

    /** Sets a parameter the way a host would, so the value goes through its own range and step. */
    static void poseParameter(AddictiveAudioProcessor& processor, const juce::String& id, float value)
    {
        auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
        auto* parameter = apvts.getParameter(id);

        jassert(parameter != nullptr);

        const auto& range = parameter->getNormalisableRange();
        parameter->setValueNotifyingHost(range.convertTo0to1(juce::jlimit(range.start, range.end, value)));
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
    static void render(OvertoneEngine& engine, juce::AudioBuffer<float>& block, juce::MidiBuffer midi)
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

        The tolerance is wider than the expected error on purpose. A negation is the one comparison
        here that is not exact even in principle: seeding a recurrence half a cycle along goes
        through sin(pi + x) rather than -sin(x), and those agree to within rounding rather than bit
        for bit.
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

static OvertoneCookTests overtoneCookTests;
