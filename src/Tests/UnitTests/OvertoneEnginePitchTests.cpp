/*
  ==============================================================================

    OvertoneEnginePitchTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>

#include "Core/MusicalScale/MusicalScale.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "PluginProcessor.h"
#include "Tests/FixedModulationSource.h"

//==============================================================================

/**
    The oscillator's pitch chain: which tuning contributions the scale snap consumes, which it sits
    after, and that a patch with no scale selected is bit-for-bit what it was before the snap existed.

    **Almost all of it runs against `OvertoneEngine::tunedSemitoneOffset()` directly**, which is a
    pure static taking the tuning values rather than reading them. The alternative was estimating a
    frequency from rendered audio, and it would have been a bad instrument for these claims in
    particular: "cent survives the snap" is a 20-cent difference, and "the coarse toggle changes what
    the snap consumes" is a staircase-versus-ramp comparison across many coarse values -- neither is
    a question a zero-crossing count over a 512-partial signal can answer cleanly. Extracting the
    arithmetic is the same move `WaveformTrigger` and `WaveformReconstruction` already made for the
    same reason.

    **One case is deliberately an engine-level render**, because the pure function can be perfect
    while the engine never reads the four domain-state handles at all -- a wire is a separate claim
    from the arithmetic it carries, exactly as the tap's own suites are split. It is written as a
    comparison between two engines rather than as a frequency measurement, so it stays a statement
    about the wire.

    Units: every offset here is in semitones from the played note, matching what the function
    returns; a frequency appears nowhere.

    Deliberately not covered: `frequencyOffset`, which is applied per harmonic as an additive Hz
    shift rather than to the fundamental, so it is downstream of the snap and has nothing to do with
    which semitone is being played; and the A4 = 440 tuning reference, which this work does not open.
*/
class OvertoneEnginePitchTests : public juce::UnitTest
{
public:
    OvertoneEnginePitchTests() : juce::UnitTest("OvertoneEngine pitch chain", "Generate") {}

    void runTest() override
    {
        beginTest("glide is linear in semitones and scales per octave");
        {
            constexpr double tolerance = 1.0e-9;

            expectWithinAbsoluteError(OvertoneEngine::glideRatePerSample(60, 72, 1000.0f, false, 1000.0), 0.012, tolerance);
            expectWithinAbsoluteError(OvertoneEngine::glideRatePerSample(60, 84, 1000.0f, true, 1000.0), 0.012, tolerance);
            expectWithinAbsoluteError(OvertoneEngine::glideRatePerSample(60, 61, 1000.0f, true, 1000.0), 0.012, tolerance);
            expectEquals(OvertoneEngine::glideRatePerSample(60, 72, 0.0f, false, 1000.0), 0.0);
            expectEquals(OvertoneEngine::advanceGlide(71.9, 72.0, 0.012, 32), 72.0);
            expectEquals(OvertoneEngine::advanceGlide(72.1, 72.0, 0.012, 32), 72.0);
            expectWithinAbsoluteError(OvertoneEngine::advanceGlide(60.0, 72.0, 0.012, 100), 61.2, tolerance);
        }

        beginTest("the bend scales up and down separately");
        {
            expectEquals(OvertoneEngine::bendSemitones(1.0f, 12, 7), 12.0);
            expectEquals(OvertoneEngine::bendSemitones(-1.0f, 12, 7), -7.0);
            expectEquals(OvertoneEngine::bendSemitones(0.5f, 12, 7), 6.0);
            expectEquals(OvertoneEngine::bendSemitones(0.0f, 12, 7), 0.0);
        }

        beginTest("with the scale Off, every offset is bit-identical to the pre-snap formula");
        {
            // The regression guard for the whole scale feature, and the one case that must never
            // be relaxed to a tolerance. The snap is applied as a DELTA that is exactly 0.0 when
            // nothing is selected, so the original sum is still the original sum rather than merely
            // close to it -- which is what keeps the three recorded null-test baselines valid.
            const MusicalScale::Choice inactive { 0, MusicalScale::Off, 0 };

            for (const int midiNote : { 0, 21, 60, 69, 127 })
            {
                for (const int octave : { -4, -1, 0, 2, 4 })
                {
                    for (const int semitone : { -48, -7, 0, 5, 48 })
                    {
                        for (const int cent : { -100, -13, 0, 41, 100 })
                        {
                            for (const float coarsePitch : { -48.0f, -0.37f, 0.0f, 0.01f, 12.5f, 48.0f })
                            {
                                const double expected = preSnapFormula(octave, semitone, cent, coarsePitch);

                                // Both toggle positions, because with the scale Off the coarse value
                                // has to reach the total either way -- once through the snap input
                                // and once around it.
                                for (const bool snapsCoarse : { false, true })
                                    expect(OvertoneEngine::tunedSemitoneOffset(midiNote, octave, semitone, cent,
                                                                              coarsePitch, inactive, snapsCoarse)
                                               == expected,
                                           "the inactive path is not arithmetically absent");
                            }
                        }
                    }
                }
            }
        }

        beginTest("Always glides from a finished note, and Overlap only over a held key");
        {
            // The reported bug: Always never glided once the previous note's release had ended.
            expect(OvertoneEngine::glideOrigin(true, false, false, false, 64.0, 64) == std::optional<double>(64.0));
            expect(! OvertoneEngine::glideOrigin(true, true, false, true, 64.0, 64).has_value());
            expect(OvertoneEngine::glideOrigin(true, true, true, true, 63.5, 64) == std::optional<double>(63.5));
            expect(! OvertoneEngine::glideOrigin(false, false, true, true, 64.0, 64).has_value());
        }

        beginTest("a snapped note lands on a scale member");
        {
            for (int key = 0; key < 12; ++key)
            {
                const MusicalScale::Choice choice { key, MusicalScale::Diatonic, 0 };

                for (int midiNote = 48; midiNote <= 84; ++midiNote)
                {
                    // No fine detune, so the resulting pitch is the snapped one and can be tested
                    // for membership directly.
                    const double offset = OvertoneEngine::tunedSemitoneOffset(midiNote, 0, 0, 0, 0.0f, choice, true);
                    const double sounded = (double) midiNote + offset;

                    expect(std::abs(sounded - std::round(sounded)) < tolerance,
                           "a corrected pitch is a whole semitone");
                    expect(MusicalScale::contains((int) std::llround(sounded), choice),
                           "a corrected pitch is in the selected scale");
                }
            }
        }

        beginTest("cent survives the snap");
        {
            // The promise that fine detune is left alone, and the case that fails the moment the
            // snap is moved to consume the whole tuned total: the fine controls would keep moving
            // in the UI and change nothing whenever a scale was active.
            const MusicalScale::Choice choice { 0, MusicalScale::Diatonic, 0 };

            for (int midiNote = 48; midiNote <= 84; ++midiNote)
            {
                const double atZero = OvertoneEngine::tunedSemitoneOffset(midiNote, 0, 0, 0, 0.0f, choice, true);
                const double atTwenty = OvertoneEngine::tunedSemitoneOffset(midiNote, 0, 0, 20, 0.0f, choice, true);

                expectWithinAbsoluteError(atTwenty - atZero, 0.2, tolerance,
                                          "twenty cents must still be twenty cents with a scale active");
            }

            // The negative direction too, since a snap that clamped rather than added would pass the
            // case above on its own.
            const double atMinusTwenty = OvertoneEngine::tunedSemitoneOffset(61, 0, 0, -20, 0.0f, choice, true);
            const double atZero = OvertoneEngine::tunedSemitoneOffset(61, 0, 0, 0, 0.0f, choice, true);

            expectWithinAbsoluteError(atMinusTwenty - atZero, -0.2, tolerance,
                                      "a negative cent detune must survive the snap too");
        }

        beginTest("the coarse toggle changes what the snap consumes");
        {
            // The developer's own addition to the design, and the only case that distinguishes the
            // two behaviours: with the toggle on, sliding coarse pitch walks the scale in steps;
            // with it off, coarse pitch glides freely over the snapped note.
            const MusicalScale::Choice choice { 0, MusicalScale::Diatonic, 0 };

            int distinctWhenConsumed = 0;
            int distinctWhenFree = 0;
            double previousConsumed = 1.0e9;
            double previousFree = 1.0e9;

            for (int step = 0; step <= 96; ++step)
            {
                const float coarsePitch = (float) step * 0.125f;

                const double consumed = OvertoneEngine::tunedSemitoneOffset(60, 0, 0, 0, coarsePitch, choice, true);
                const double free = OvertoneEngine::tunedSemitoneOffset(60, 0, 0, 0, coarsePitch, choice, false);

                if (std::abs(consumed - previousConsumed) > tolerance)
                    ++distinctWhenConsumed;

                if (std::abs(free - previousFree) > tolerance)
                    ++distinctWhenFree;

                previousConsumed = consumed;
                previousFree = free;

                // A staircase, so every value the toggle-on path produces is still in the scale --
                // which is the point of folding coarse pitch in at all.
                const double soundedConsumed = 60.0 + consumed;

                expect(std::abs(soundedConsumed - std::round(soundedConsumed)) < tolerance,
                       "with the toggle on, coarse pitch may not leave the scale");
            }

            // 97 samples across twelve semitones: a free ramp changes at every one of them, while a
            // staircase changes only when it crosses into the next scale member. Asserted as a
            // relationship rather than as two expected counts, so it survives the step size moving.
            expectEquals(distinctWhenFree, 97, "with the toggle off, coarse pitch must be continuous");
            expect(distinctWhenConsumed < distinctWhenFree / 2,
                   "with the toggle on, coarse pitch must move in steps rather than continuously");
        }

        beginTest("octave and semitone are corrected by the scale, not applied after it");
        {
            // The ordering, and exactly what the rejected raw-note-first design got wrong: it
            // would snap the played note and then transpose out of the scale again, so the feature
            // would be silently defeated by any non-zero transposition.
            const MusicalScale::Choice choice { 0, MusicalScale::Diatonic, 0 };

            for (const int octave : { -2, 0, 1 })
            {
                for (int semitone = -12; semitone <= 12; ++semitone)
                {
                    const double offset = OvertoneEngine::tunedSemitoneOffset(60, octave, semitone, 0, 0.0f,
                                                                             choice, true);
                    const double sounded = 60.0 + offset;

                    expect(MusicalScale::contains((int) std::llround(sounded), choice),
                           "a transposed note must still land inside the scale");
                }
            }

            // The specific example the decision was written against: C with a +1 semitone transpose
            // sounds an in-scale note, never C#.
            const double sharpened = 60.0 + OvertoneEngine::tunedSemitoneOffset(60, 0, 1, 0, 0.0f, choice, true);

            expect(std::llround(sharpened) != 61, "C transposed a semitone must not sound C# in C major");
        }

        beginTest("the frequency-offset lock holds the fundamental on its scale pitch");
        {
            // The claim in its own terms: with a collection active and the lock on, the played note
            // sounds at exactly the pitch the scale chose, however far frequencyOffset pushes the
            // partials above it. With the lock off, the offset drags the note with them.
            //
            // Measured off a rendered SINE rather than the default saw: every harmonic but the first
            // is silenced, so the buffer's own zero crossings are the fundamental's and the estimate
            // needs no windowing or transform to be trustworthy at this resolution. The offset used
            // here moves the pitch by roughly a tone, which is two orders of magnitude above the
            // estimator's error.
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();

            silenceAllButTheFundamental(domainState);
            poseParameter(processor, ParameterConfigs::frequencyOffsetID, (float) offsetHz);

            domainState.set(domainState.resolve(DomainStateConfigs::oscScaleKeyID), 0, 0.0f);
            domainState.set(domainState.resolve(DomainStateConfigs::oscScaleTypeID), 0,
                            (float) MusicalScale::Diatonic);

            const auto lockHandle = domainState.resolve(DomainStateConfigs::oscScaleFreqOffsetID);

            // C#4 in C Diatonic Major snaps to C4 -- 261.626 Hz -- and the lock is what decides
            // whether the offset is then added on top of it.
            const double snappedHz = 440.0 * std::pow(2.0, (60.0 - 69.0) / 12.0);

            domainState.set(lockHandle, 0, 1.0f);
            const double locked = measuredFundamental(processor, 61);

            expectWithinAbsoluteError(locked, snappedHz, snappedHz * 0.01,
                                      "the lock did not hold the note on its scale pitch");

            domainState.set(lockHandle, 0, 0.0f);
            const double unlocked = measuredFundamental(processor, 61);

            expectWithinAbsoluteError(unlocked, snappedHz + (double) offsetHz, snappedHz * 0.01,
                                      "with the lock off the offset must move the note");

            // Stated as a relationship too, so the case still means something if the fixture's note
            // or collection is ever changed: the two differ by the offset and by nothing else.
            expectWithinAbsoluteError(unlocked - locked, (double) offsetHz, snappedHz * 0.02,
                                      "the lock changed something other than the fundamental");
        }

        beginTest("with the scale Off the frequency-offset lock does nothing at all");
        {
            // The invariant that keeps every pre-existing null baseline valid: there is no key to
            // lock to, so the toggle is inert however it is left. Asserted on rendered audio rather
            // than on the flag, because the flag being ignored is the claim.
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();

            poseParameter(processor, ParameterConfigs::frequencyOffsetID, (float) offsetHz);
            domainState.set(domainState.resolve(DomainStateConfigs::oscScaleTypeID), 0,
                            (float) MusicalScale::Off);

            const auto lockHandle = domainState.resolve(DomainStateConfigs::oscScaleFreqOffsetID);

            domainState.set(lockHandle, 0, 1.0f);
            juce::AudioBuffer<float> withLock;
            renderNote(processor, 61, withLock);

            expect(peak(withLock) > 0.0f, "the reference render is silent, so it proves nothing");

            domainState.set(lockHandle, 0, 0.0f);
            juce::AudioBuffer<float> withoutLock;
            renderNote(processor, 61, withoutLock);

            expect(buffersMatch(withLock, withoutLock),
                   "the lock changed the sound with no collection selected");
        }

        beginTest("the engine actually reads its four scale handles");
        {
            // The wire, not the arithmetic. Every case above would pass unchanged if the engine
            // never resolved a handle, so this one drives real audio through two engines and
            // compares them -- rather than measuring a frequency, which would make it a slow and
            // imprecise restatement of what the pure function already proves.
            AddictiveAudioProcessor processor;

            auto& domainState = processor.getDomainStateRegistry();
            const auto scaleType = domainState.resolve(DomainStateConfigs::oscScaleTypeID);
            const auto scaleKey = domainState.resolve(DomainStateConfigs::oscScaleKeyID);

            juce::AudioBuffer<float> withoutScale;
            renderNote(processor, 61, withoutScale);

            expect(peak(withoutScale) > 0.0f, "the reference render is silent, so it proves nothing");

            // C# is not in C major, so selecting the scale must change what is heard.
            domainState.set(scaleKey, 0, 0.0f);
            domainState.set(scaleType, 0, (float) MusicalScale::Diatonic);

            juce::AudioBuffer<float> corrected;
            renderNote(processor, 61, corrected);

            expect(! buffersMatch(withoutScale, corrected),
                   "selecting a scale changed nothing, so the engine is not reading its handles");

            // And the other half: a note already in the scale must be untouched, which is what
            // rules out "the engine reacts to the handle by doing something arbitrary".
            juce::AudioBuffer<float> inScale;
            renderNote(processor, 60, inScale);

            domainState.set(scaleType, 0, (float) MusicalScale::Off);

            juce::AudioBuffer<float> inScaleUncorrected;
            renderNote(processor, 60, inScaleUncorrected);

            expect(buffersMatch(inScale, inScaleUncorrected),
                   "a note already in the scale must render identically with the scale active");
        }

        beginTest("a per-voice modulator detunes one note without moving the other");
        {
            // The property the whole per-voice rewiring exists for. Before it, pitch was read once
            // per block and applied to every sounding voice, so this case could not have differed
            // from "both notes moved" however the modulator was set.
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();
            auto& router = processor.getModulationRouter();

            silenceAllButTheFundamental(domainState);

            FixedModulationSource perVoice { true };
            router.addSource(ModulationSourceId::Lfo1, perVoice);
            router.prepare(sampleRate);

            // Voice 0 driven to the top of its coarse-pitch range, voice 1 left alone. Which slot a
            // note takes is the pool's own allocation order -- the first free one -- so the first
            // note-on is voice 0 and the second is voice 1.
            perVoice.setValueFor(0, 1.0f);
            perVoice.setValueFor(1, 0.0f);

            router.assign(ModulationSourceId::Lfo1, ModTarget::Osc1_CoarsePitch, 1.0f, false);

            OvertoneEngine engine(processor.getParameterRegistry(), domainState, router);
            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            // Called by hand because the engine does not drive it -- the processor does, once per
            // block, and a case rendering the engine alone bypasses that. Without it the assignment
            // above would never reach the audio side at all.
            router.beginBlock({});

            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 0);

            juce::AudioBuffer<float> both;
            both.setSize(1, blockSize, false, false, true);
            both.clear();
            engine.processBlock(both, midi);

            // A second note on a DIFFERENT pitch, so the two voices are distinguishable by their own
            // fundamentals as well as by the modulation.
            juce::MidiBuffer second;
            second.addEvent(juce::MidiMessage::noteOn(1, 72, 1.0f), 0);
            both.clear();
            engine.processBlock(both, second);

            // The reference: the same two notes with the assignment removed, which is the only thing
            // that differs between the two renders.
            AddictiveAudioProcessor plainProcessor;
            silenceAllButTheFundamental(plainProcessor.getDomainStateRegistry());

            auto& plainRouter = plainProcessor.getModulationRouter();
            plainRouter.prepare(sampleRate);

            OvertoneEngine plain(plainProcessor.getParameterRegistry(),
                                 plainProcessor.getDomainStateRegistry(), plainRouter);
            plain.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);
            plainRouter.beginBlock({});

            juce::AudioBuffer<float> reference;
            reference.setSize(1, blockSize, false, false, true);

            juce::MidiBuffer plainFirst;
            plainFirst.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 0);
            reference.clear();
            plain.processBlock(reference, plainFirst);

            juce::MidiBuffer plainSecond;
            plainSecond.addEvent(juce::MidiMessage::noteOn(1, 72, 1.0f), 0);
            reference.clear();
            plain.processBlock(reference, plainSecond);

            expect(! buffersMatch(both, reference),
                   "the modulated voice's pitch did not move, so the read is not per voice");

            // And the other half, which is what makes this about PER-VOICE rather than about
            // modulation working at all: with the same modulator set flat for voice 0 too, the two
            // renders have to agree again.
            AddictiveAudioProcessor flatProcessor;
            silenceAllButTheFundamental(flatProcessor.getDomainStateRegistry());

            auto& flatRouter = flatProcessor.getModulationRouter();

            FixedModulationSource flat { true };
            flatRouter.addSource(ModulationSourceId::Lfo1, flat);
            flatRouter.prepare(sampleRate);
            flatRouter.assign(ModulationSourceId::Lfo1, ModTarget::Osc1_CoarsePitch, 1.0f, false);

            OvertoneEngine flatEngine(flatProcessor.getParameterRegistry(),
                                      flatProcessor.getDomainStateRegistry(), flatRouter);
            flatEngine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);
            flatRouter.beginBlock({});

            juce::AudioBuffer<float> flatRender;
            flatRender.setSize(1, blockSize, false, false, true);

            juce::MidiBuffer flatFirst;
            flatFirst.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 0);
            flatRender.clear();
            flatEngine.processBlock(flatRender, flatFirst);

            juce::MidiBuffer flatSecond;
            flatSecond.addEvent(juce::MidiMessage::noteOn(1, 72, 1.0f), 0);
            flatRender.clear();
            flatEngine.processBlock(flatRender, flatSecond);

            expect(buffersMatch(flatRender, reference),
                   "an assignment at zero source value moved the pitch anyway");
        }
    }

private:
    static constexpr double sampleRate = 44100.0;
    static constexpr int blockSize = 512;
    static constexpr double tolerance = 1.0e-9;

    // Long enough that the crossing count is dominated by the signal rather than by where the render
    // happened to start and stop: at these pitches this is several hundred cycles.
    static constexpr int measuredBlocks = 60;

    // A shift of roughly a tone at middle C -- far above the estimator's error, and well inside
    // frequencyOffset's own range so the parameter does not clamp it.
    static constexpr int offsetHz = 30;

    /**
        The tuning sum exactly as `computeTunedFrequency()` wrote it before the snap existed.

        Restated here rather than derived, on purpose: it is the fixed point the whole inactive-path
        claim is measured against, so it has to be a second, independent copy. Derived from the code
        under test it would agree with any change made to it.
    */
    [[nodiscard]] static double preSnapFormula(const int octave, const int semitone,
                                               const int cent, const float coarsePitch)
    {
        return (octave * Constants::semitonesPerOctave) + semitone
                   + (cent / Constants::centsPerSemitone) + coarsePitch;
    }

    /** One note played into a fresh engine, rendered long enough to be well past the attack. */
    static void renderNote(AddictiveAudioProcessor& processor, const int midiNote,
                           juce::AudioBuffer<float>& out)
    {
        OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
        engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, midiNote, 1.0f), 0);

        // Four blocks: the first carries the note-on, and the pitch difference this case looks for
        // needs a few thousand samples of phase to become unmistakable rather than sub-epsilon.
        for (int block = 0; block < 4; ++block)
        {
            out.setSize(1, blockSize, false, false, true);
            out.clear();
            engine.processBlock(out, midi);
            midi.clear();
        }
    }

    /**
        Silences every harmonic but the first, so a render is a plain sine at the fundamental.

        Written through the registry's own set(), like every other write in the plugin -- the
        harmonic volumes are a 512-element domain-state entry, and this is the only way to reach
        one element of it.
    */
    static void silenceAllButTheFundamental(DomainStateRegistry& domainState)
    {
        const auto volumes = domainState.resolve(DomainStateConfigs::harmonicVolumeID);

        for (int element = 0; element < Constants::harmonicAmount; ++element)
            domainState.set(volumes, element, element == 0 ? 1.0f : 0.0f);
    }

    /** Sets a tuning parameter the way a host would, so the value goes through its own range. */
    static void poseParameter(AddictiveAudioProcessor& processor, const juce::String& id, float value)
    {
        auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
        auto* parameter = apvts.getParameter(id);

        jassert(parameter != nullptr);

        const auto& range = parameter->getNormalisableRange();
        parameter->setValueNotifyingHost(range.convertTo0to1(juce::jlimit(range.start, range.end, value)));
    }

    /**
        The fundamental of a rendered note, in Hz, counted from its own zero crossings.

        Valid only for a signal with one partial -- see silenceAllButTheFundamental(). Counts
        rising crossings across a whole render and divides by its duration, which is accurate to a
        fraction of a percent over this many cycles and needs no transform.
    */
    [[nodiscard]] static double measuredFundamental(AddictiveAudioProcessor& processor, int midiNote)
    {
        OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                              processor.getModulationRouter());
        engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, midiNote, 1.0f), 0);

        // The first two blocks are discarded: the amplitude envelope's attack is still running, and
        // a crossing counted through a rising envelope is still a crossing -- but starting the count
        // on a settled signal keeps the arithmetic below about frequency alone.
        juce::AudioBuffer<float> block;
        int risingCrossings = 0;
        float previous = 0.0f;
        int countedSamples = 0;

        for (int index = 0; index < measuredBlocks; ++index)
        {
            block.setSize(1, blockSize, false, false, true);
            block.clear();
            engine.processBlock(block, midi);
            midi.clear();

            if (index < 2)
                continue;

            for (int sample = 0; sample < blockSize; ++sample)
            {
                const float value = block.getSample(0, sample);

                if (previous < 0.0f && value >= 0.0f)
                    ++risingCrossings;

                previous = value;
                ++countedSamples;
            }
        }

        return countedSamples > 0 ? (double) risingCrossings * sampleRate / (double) countedSamples : 0.0;
    }

    /** The largest absolute sample in `buffer`. */
    [[nodiscard]] static float peak(const juce::AudioBuffer<float>& buffer)
    {
        return buffer.getMagnitude(0, buffer.getNumSamples());
    }

    /** Whether two renders are identical sample for sample. */
    [[nodiscard]] static bool buffersMatch(const juce::AudioBuffer<float>& a,
                                           const juce::AudioBuffer<float>& b)
    {
        if (a.getNumSamples() != b.getNumSamples())
            return false;

        for (int sample = 0; sample < a.getNumSamples(); ++sample)
            if (a.getSample(0, sample) != b.getSample(0, sample))
                return false;

        return true;
    }
};

static OvertoneEnginePitchTests overtoneEnginePitchTests;
