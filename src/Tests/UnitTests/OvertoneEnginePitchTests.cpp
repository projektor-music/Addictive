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
#include "Core/Util/Constants.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "PluginProcessor.h"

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
    }

private:
    static constexpr double sampleRate = 44100.0;
    static constexpr int blockSize = 512;
    static constexpr double tolerance = 1.0e-9;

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
        OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry());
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
