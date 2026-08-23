/*
  ==============================================================================

    AhdsrEnvelopeTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>
#include <vector>

#include "Modulation/Ahdsr/AhdsrEnvelope.h"
#include "Tests/AllocationCounter.h"

//==============================================================================

/**
    Covers the anchor envelope's state machine end to end, which is possible only because the class
    knows nothing about parameters, the registry or a processor.

    Two of these are load-bearing beyond ordinary correctness. **Determinism** is what makes the
    whole null-testing suite meaningful for a modulated render -- if two instances given identical
    input could diverge, no audio baseline involving this envelope would mean anything.
    **Allocation-freedom** is a hard requirement of every audio-thread path, and it is asserted here
    rather than assumed, because nothing about the source code makes it visible: a future edit
    reaching for a juce::String in a log line would compile and pass every other test in this file.
*/
class AhdsrEnvelopeTests : public juce::UnitTest
{
public:
    AhdsrEnvelopeTests() : juce::UnitTest("AhdsrEnvelope", "Modulation") {}

    /** Advances `count` samples, returning the last level. */
    static float run(AhdsrEnvelope& envelope, const AhdsrEnvelope::Settings& settings, int count)
    {
        float last = 0.0f;
        for (int i = 0; i < count; ++i)
            last = envelope.nextSample(settings);

        return last;
    }

    /** Advances until the envelope leaves `stage`, returning how many samples that took. */
    static int samplesInStage(AhdsrEnvelope& envelope, const AhdsrEnvelope::Settings& settings,
                              AhdsrEnvelope::Stage stage, int limit = 2'000'000)
    {
        int samples = 0;
        while (envelope.getStage() == stage && samples < limit)
        {
            envelope.nextSample(settings);
            ++samples;
        }

        return samples;
    }

    void runTest() override
    {
        using Stage = AhdsrEnvelope::Stage;
        using Settings = AhdsrEnvelope::Settings;

        beginTest("a note runs Attack -> Hold -> Decay -> Sustain and stays there");
        {
            Settings settings;
            settings.attackMs = 5.0f;
            settings.holdMs = 3.0f;
            settings.decayMs = 10.0f;
            settings.sustainGain = 0.5f;

            AhdsrEnvelope envelope;
            envelope.prepare(44100.0);

            expect(envelope.getStage() == Stage::Idle);
            expect(! envelope.isActive());

            envelope.noteOn();
            expect(envelope.getStage() == Stage::Attack);
            expect(envelope.isActive());

            samplesInStage(envelope, settings, Stage::Attack);
            expect(envelope.getStage() == Stage::Hold);

            samplesInStage(envelope, settings, Stage::Hold);
            expect(envelope.getStage() == Stage::Decay);

            samplesInStage(envelope, settings, Stage::Decay);
            expect(envelope.getStage() == Stage::Sustain);

            // Sustain is a level, not a duration -- only a note-off leaves it. A second of samples
            // is far past every stage time above, so anything but Sustain here is a stage exiting
            // on its own.
            run(envelope, settings, 44100);
            expect(envelope.getStage() == Stage::Sustain, "Sustain must not time out");
            expect(envelope.isActive());
        }

        beginTest("attack ends at exactly 1.0, and decay ends at exactly the sustain gain");
        {
            Settings settings;
            settings.attackMs = 5.0f;
            settings.holdMs = 0.0f;
            settings.decayMs = 10.0f;
            settings.sustainGain = 0.25f;

            // Bent well off linear in both directions, because the endpoints are the claim: a curve
            // whose ends were merely approached would show it here and not at linear.
            settings.attackShape = 0.8f;
            settings.decayShape = 0.2f;

            AhdsrEnvelope envelope;
            envelope.prepare(44100.0);
            envelope.noteOn();

            samplesInStage(envelope, settings, Stage::Attack);
            expectWithinAbsoluteError(envelope.getLevel(), 1.0f, 0.0f);

            samplesInStage(envelope, settings, Stage::Hold);
            samplesInStage(envelope, settings, Stage::Decay);
            expectWithinAbsoluteError(envelope.getLevel(), 0.25f, 0.0f);
        }

        beginTest("stage durations match their milliseconds at 44100 and at 96000");
        {
            for (const double rate : { 44100.0, 96000.0 })
            {
                Settings settings;
                settings.attackMs = 10.0f;
                settings.holdMs = 4.0f;
                settings.decayMs = 20.0f;
                settings.sustainGain = 0.5f;
                settings.releaseMs = 30.0f;

                AhdsrEnvelope envelope;
                envelope.prepare(rate);
                envelope.noteOn();

                const auto expected = [rate](float ms) { return (int) std::lround(ms * rate / 1000.0); };

                // One sample of tolerance, which is the documented contract rather than a fudge:
                // a stage transition emits its own end level, so a boundary can land on either
                // side of the exact sample count.
                expectWithinAbsoluteError((float) samplesInStage(envelope, settings, Stage::Attack),
                                          (float) expected(settings.attackMs), 1.0f);
                expectWithinAbsoluteError((float) samplesInStage(envelope, settings, Stage::Hold),
                                          (float) expected(settings.holdMs), 1.0f);
                expectWithinAbsoluteError((float) samplesInStage(envelope, settings, Stage::Decay),
                                          (float) expected(settings.decayMs), 1.0f);

                envelope.noteOff();
                expectWithinAbsoluteError((float) samplesInStage(envelope, settings, Stage::Release),
                                          (float) expected(settings.releaseMs), 1.0f);
                expect(envelope.getStage() == Stage::Idle);
            }
        }

        beginTest("a zero-length hold costs one sample at 1.0, with no discontinuity and no NaN");
        {
            Settings settings;
            settings.attackMs = 2.0f;
            settings.holdMs = 0.0f;
            settings.decayMs = 10.0f;
            settings.sustainGain = 0.5f;

            AhdsrEnvelope envelope;
            envelope.prepare(44100.0);
            envelope.noteOn();

            samplesInStage(envelope, settings, Stage::Attack);
            expect(envelope.getStage() == Stage::Hold);

            // Exactly one, not zero and not an infinite loop: the documented cost of every boundary
            // level being exact. A divide by the zero duration would show up as a NaN instead.
            const int held = samplesInStage(envelope, settings, Stage::Hold);
            expectEquals(held, 1);
            expect(! std::isnan(envelope.getLevel()));

            // Attack ends at 1.0, hold holds 1.0, decay starts just below it -- so the join is
            // continuous even though a sample was spent on a stage with no length.
            expect(envelope.getStage() == Stage::Decay);
            const float firstDecay = envelope.nextSample(settings);
            expect(firstDecay <= 1.0f && firstDecay > 0.5f);
            expect(! std::isnan(firstDecay));
        }

        beginTest("every stage at zero length still reaches sustain, without spinning or a NaN");
        {
            // Not reachable through the registered parameter ranges, three of which have non-zero
            // minimums -- but the class is public and must not hang or divide by zero on it.
            Settings settings;
            settings.attackMs = 0.0f;
            settings.holdMs = 0.0f;
            settings.decayMs = 0.0f;
            settings.sustainGain = 0.75f;

            AhdsrEnvelope envelope;
            envelope.prepare(44100.0);
            envelope.noteOn();

            run(envelope, settings, 8);
            expect(envelope.getStage() == Stage::Sustain);
            expectWithinAbsoluteError(envelope.getLevel(), 0.75f, 1.0e-6f);
        }

        beginTest("note-off mid-attack releases from the current level, not from 1.0");
        {
            Settings settings;
            settings.attackMs = 100.0f;
            settings.sustainGain = 1.0f;
            settings.releaseMs = 50.0f;

            AhdsrEnvelope envelope;
            envelope.prepare(44100.0);
            envelope.noteOn();

            // A quarter of the way into a linear attack.
            const float atRelease = run(envelope, settings, 1102);
            expect(atRelease > 0.2f && atRelease < 0.3f, "expected roughly a quarter, got "
                                                             + juce::String(atRelease));

            envelope.noteOff();
            expect(envelope.getStage() == Stage::Release);

            // The defect this guards is a jump UP to 1.0 at the note-off, which is what assuming
            // the release starts from sustain would produce.
            const float firstRelease = envelope.nextSample(settings);
            expect(firstRelease <= atRelease, "release jumped up: " + juce::String(firstRelease)
                                                  + " from " + juce::String(atRelease));
            expect(firstRelease > 0.0f);
        }

        beginTest("isActive() stays true throughout release and goes false exactly at Idle");
        {
            Settings settings;
            settings.attackMs = 1.0f;
            settings.holdMs = 0.0f;
            settings.decayMs = 1.0f;
            settings.sustainGain = 0.5f;
            settings.releaseMs = 20.0f;

            AhdsrEnvelope envelope;
            envelope.prepare(44100.0);
            envelope.noteOn();

            run(envelope, settings, 500);
            envelope.noteOff();

            // The engine frees a voice on this going false, so a single false reading during
            // release would cut every note's tail off.
            while (envelope.getStage() == Stage::Release)
            {
                expect(envelope.isActive(), "isActive() went false during release");
                envelope.nextSample(settings);
            }

            expect(envelope.getStage() == Stage::Idle);
            expect(! envelope.isActive());
            expectWithinAbsoluteError(envelope.getLevel(), 0.0f, 0.0f);
        }

        beginTest("reset() returns to Idle at zero immediately, with no release");
        {
            Settings settings;
            AhdsrEnvelope envelope;
            envelope.prepare(44100.0);
            envelope.noteOn();
            run(envelope, settings, 64);

            envelope.reset();
            expect(envelope.getStage() == Stage::Idle);
            expect(! envelope.isActive());
            expectWithinAbsoluteError(envelope.getLevel(), 0.0f, 0.0f);
        }

        beginTest("two instances given identical input produce bit-identical output");
        {
            Settings settings;
            settings.attackMs = 7.0f;
            settings.holdMs = 2.0f;
            settings.decayMs = 13.0f;
            settings.sustainGain = 0.6f;
            settings.releaseMs = 21.0f;
            settings.attackShape = 0.3f;
            settings.decayShape = 0.7f;
            settings.releaseShape = 0.4f;

            AhdsrEnvelope a;
            AhdsrEnvelope b;
            a.prepare(48000.0);
            b.prepare(48000.0);
            a.noteOn();
            b.noteOn();

            // Bit-identical, not within a tolerance. Determinism is what makes an audio baseline
            // involving this envelope mean anything at all, so an epsilon here would be testing a
            // weaker claim than the one being relied on.
            bool identical = true;
            for (int i = 0; i < 4000; ++i)
            {
                if (i == 2000)
                {
                    a.noteOff();
                    b.noteOff();
                }

                if (a.nextSample(settings) != b.nextSample(settings))
                {
                    identical = false;
                    break;
                }
            }

            expect(identical, "two identically-driven envelopes diverged");
        }

        beginTest("nextSample() allocates nothing");
        {
            Settings settings;
            settings.attackMs = 5.0f;
            settings.decayMs = 5.0f;
            settings.sustainGain = 0.5f;
            settings.releaseMs = 5.0f;

            AhdsrEnvelope envelope;
            envelope.prepare(44100.0);

            int noteOnAllocations = 0;
            int renderAllocations = 0;

            {
                // Read into a local inside the scope and asserted outside it: expect() itself
                // builds juce::Strings, which the counter would otherwise attribute to the code
                // under test.
                AllocationCounting::ScopedCounter counter;

                envelope.noteOn();
                noteOnAllocations = counter.getCount();
            }

            {
                AllocationCounting::ScopedCounter counter;

                // Long enough to cross every stage boundary, since a transition is the one place
                // this class does anything other than arithmetic.
                for (int i = 0; i < 2000; ++i)
                    envelope.nextSample(settings);

                envelope.noteOff();

                for (int i = 0; i < 2000; ++i)
                    envelope.nextSample(settings);

                renderAllocations = counter.getCount();
            }

            expectEquals(noteOnAllocations, 0, "noteOn() allocated");
            expectEquals(renderAllocations, 0, "nextSample()/noteOff() allocated");
        }
    }
};

static AhdsrEnvelopeTests ahdsrEnvelopeTests;
