/*
  ==============================================================================

    LfoOscillatorTests.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>
#include <vector>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Modulation/Lfo/LfoOscillator.h"
#include "Modulation/Lfo/LfoTiming.h"
#include "PluginProcessor.h"
#include "Tests/AllocationCounter.h"

//==============================================================================

namespace
{
    constexpr double sampleRate = 48000.0;

    /** One chunk's worth of samples, which is the only size the router ever advances a source by. */
    constexpr int chunk = Constants::modulationChunkSamples;
}

//==============================================================================

/**
    Covers the one thing an LFO has to get right: where its phase is after a known amount of time.

    Two cases here are load-bearing beyond ordinary correctness, for the reasons AhdsrEnvelopeTests'
    two are. **Determinism** is what makes a null-test baseline of a modulated render mean anything
    -- if two instances driven identically could diverge, no audio baseline involving this class
    would hold. **Chunk-size independence** is the other half of that: the router advances on a fixed
    grid precisely so a preset renders the same at any buffer size, and a source whose phase depended
    on the chunk length would defeat it from the inside.

    The curve is left at its declared default throughout. What is under test is the phase, and
    reading a value through a shape the case also had to set up would make every assertion depend on
    DrawableCurve as well -- which has its own suite.

    Deliberately not covered: what a phase MEANS to a consumer, which belongs to the router's suite,
    and the card's playhead, which is a UI concern with no arithmetic of its own.
*/
class LfoOscillatorTests  : public juce::UnitTest
{
public:
    LfoOscillatorTests() : juce::UnitTest("LfoOscillator", "Modulation") {}

    //==============================================================================
    /** A processor, its two registries, and one LFO prepared over them. */
    struct Fixture
    {
        Fixture()
            : lfo(processor.getModulationRouter(), processor.getDomainStateRegistry())
        {
            domainState = &processor.getDomainStateRegistry();

            timebase = domainState->resolve(DomainStateConfigs::lfo1TimebaseID);
            trigger  = domainState->resolve(DomainStateConfigs::lfo1TriggerID);
            division = domainState->resolve(DomainStateConfigs::lfo1DivisionID);

            lfo.prepare(sampleRate);
        }

        /** Sets the free rate through the parameter, which is the only way the LFO reads it. */
        void setRateHz(const float hz)
        {
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
            auto* parameter = apvts.getParameter(ParameterConfigs::lfo1RateID);

            parameter->setValueNotifyingHost(parameter->getNormalisableRange().convertTo0to1(hz));
        }

        void setTimebase(const LfoTimebase value) { domainState->set(timebase, 0, (float) (int) value); }
        void setTrigger(const LfoTrigger value)   { domainState->set(trigger, 0, (float) (int) value); }
        void setDivision(const int value)         { domainState->set(division, 0, (float) value); }

        /** Advances `count` chunks of `size` samples each, at `context`'s transport. */
        void run(const int count, const int size, const ModulationContext& context = {})
        {
            for (int i = 0; i < count; ++i)
                lfo.advance(size, context);
        }

        AddictiveAudioProcessor processor;
        LfoOscillator lfo;

        DomainStateRegistry* domainState = nullptr;
        DomainStateRegistry::Handle timebase;
        DomainStateRegistry::Handle trigger;
        DomainStateRegistry::Handle division;
    };

    //==============================================================================
    void runTest() override
    {
        beginTest("a full cycle at 1 Hz takes exactly one second of samples");
        {
            Fixture fixture;
            fixture.setTimebase(LfoTimebase::Hertz);
            fixture.setTrigger(LfoTrigger::Free);
            fixture.setRateHz(1.0f);

            // A second of samples divides into a whole number of chunks at 48 kHz, so the phase
            // lands exactly on the wrap rather than a fraction past it.
            fixture.run((int) sampleRate / chunk, chunk);

            expectWithinAbsoluteError(fixture.lfo.getPhase(0), 0.0f, 1.0e-4f,
                                      "one second at 1 Hz did not complete exactly one cycle");

            fixture.run((int) sampleRate / (chunk * 4), chunk);

            expectWithinAbsoluteError(fixture.lfo.getPhase(0), 0.25f, 1.0e-4f,
                                      "a further quarter second did not reach a quarter cycle");
        }

        beginTest("reset() reproduces a value sequence exactly");
        {
            Fixture first;
            first.setTimebase(LfoTimebase::Hertz);
            first.setTrigger(LfoTrigger::Free);
            first.setRateHz(3.7f);

            std::vector<float> before;
            std::vector<float> after;

            for (int i = 0; i < 400; ++i)
            {
                first.lfo.advance(chunk, {});
                before.push_back(first.lfo.valueFor(0));
            }

            first.lfo.reset();

            for (int i = 0; i < 400; ++i)
            {
                first.lfo.advance(chunk, {});
                after.push_back(first.lfo.valueFor(0));
            }

            expect(before == after, "a render after reset() diverged from the first one");
        }

        beginTest("two voices triggered a chunk apart differ in Note and agree in Free");
        {
            Fixture fixture;
            fixture.setTimebase(LfoTimebase::Hertz);
            fixture.setTrigger(LfoTrigger::Note);
            fixture.setRateHz(1.0f);

            fixture.lfo.noteOn(0);
            fixture.run(1, chunk);
            fixture.lfo.noteOn(1);
            fixture.run(1, chunk);

            expect(fixture.lfo.isPerVoice(), "Note trigger did not report itself per-voice");
            expect(fixture.lfo.getPhase(0) > fixture.lfo.getPhase(1),
                   "the earlier voice was not further through its cycle");

            fixture.setTrigger(LfoTrigger::Free);

            expect(! fixture.lfo.isPerVoice(), "Free trigger reported itself per-voice");
            expectEquals(fixture.lfo.getPhase(0), fixture.lfo.getPhase(1),
                         "two voices read different phases in Free");
        }

        beginTest("a continued voice takes over another voice's phase in Note");
        {
            Fixture fixture;
            fixture.setTimebase(LfoTimebase::Hertz);
            fixture.setTrigger(LfoTrigger::Note);
            fixture.setRateHz(1.0f);

            fixture.lfo.noteOn(0);
            fixture.run(4410 / chunk, chunk);
            fixture.run(1, 4410 % chunk);
            fixture.lfo.noteOnContinuing(1, 0);

            expectEquals(fixture.lfo.getPhase(1), fixture.lfo.getPhase(0));

            fixture.run(1, chunk);
            expectEquals(fixture.lfo.getPhase(1), fixture.lfo.getPhase(0));
        }

        beginTest("Envelope plays one cycle and holds its end until the next note-on");
        {
            Fixture fixture;
            fixture.setTimebase(LfoTimebase::Hertz);
            fixture.setTrigger(LfoTrigger::Envelope);
            fixture.setRateHz(1.0f);

            fixture.lfo.noteOn(0);
            fixture.run((int) (sampleRate * 1.5) / chunk, chunk);
            expectEquals(fixture.lfo.getPhase(0), 1.0f);

            fixture.lfo.noteOn(0);
            expectEquals(fixture.lfo.getPhase(0), 0.0f);
        }

        beginTest("Transport at ppq 2.0 on a 1/4 division sits at phase 0");
        {
            Fixture fixture;
            fixture.setTimebase(LfoTimebase::Beat);
            fixture.setTrigger(LfoTrigger::Transport);
            fixture.setDivision(DomainStateConfigs::lfo1DivisionDefault);

            ModulationContext context;
            context.isPlaying = true;
            context.ppqPosition = 2.0;

            fixture.run(1, chunk, context);

            expectWithinAbsoluteError(fixture.lfo.getPhase(0), 0.0f, 1.0e-5f,
                                      "two whole quarter notes did not land on a cycle boundary");

            context.ppqPosition = 2.5;
            fixture.run(1, chunk, context);

            expectWithinAbsoluteError(fixture.lfo.getPhase(0), 0.5f, 1.0e-5f,
                                      "half a quarter note did not land halfway through the cycle");
        }

        beginTest("a stopped transport keeps the phase moving rather than freezing it");
        {
            Fixture fixture;
            fixture.setTimebase(LfoTimebase::Beat);
            fixture.setTrigger(LfoTrigger::Transport);
            fixture.setDivision(DomainStateConfigs::lfo1DivisionDefault);

            ModulationContext context;
            context.isPlaying = false;
            context.ppqPosition = 0.0;

            fixture.run(1, chunk, context);
            const auto firstPhase = fixture.lfo.getPhase(0);

            fixture.run(1, chunk, context);

            expect(fixture.lfo.getPhase(0) > firstPhase,
                   "a stopped transport froze the phase instead of falling back to the accumulator");
        }

        beginTest("the same render is identical at chunk sizes 1 and 32");
        {
            Fixture coarse;
            coarse.setTimebase(LfoTimebase::Hertz);
            coarse.setTrigger(LfoTrigger::Free);
            coarse.setRateHz(2.0f);

            Fixture fine;
            fine.setTimebase(LfoTimebase::Hertz);
            fine.setTrigger(LfoTrigger::Free);
            fine.setRateHz(2.0f);

            const int totalSamples = chunk * 500;

            coarse.run(totalSamples / chunk, chunk);
            fine.run(totalSamples, 1);

            // Not exact: an accumulator summing 16,000 increments of one sample each carries more
            // rounding than one summing 500 of thirty-two. What the grid guarantees is that the two
            // describe the same position, not the same bit pattern.
            expectWithinAbsoluteError(fine.lfo.getPhase(0), coarse.lfo.getPhase(0), 1.0e-3f,
                                      "the phase depended on the chunk size it was advanced in");
        }

        beginTest("a synced rate follows the tempo, and a dotted cycle is half as long again");
        {
            const auto straight = LfoTiming::cyclesPerSecond(LfoTimebase::Beat, 0.0f,
                                                             DomainStateConfigs::lfo1DivisionDefault, 120.0);
            const auto dotted = LfoTiming::cyclesPerSecond(LfoTimebase::BeatDotted, 0.0f,
                                                           DomainStateConfigs::lfo1DivisionDefault, 120.0);
            const auto triplet = LfoTiming::cyclesPerSecond(LfoTimebase::BeatTriplet, 0.0f,
                                                            DomainStateConfigs::lfo1DivisionDefault, 120.0);

            // 120 BPM is two quarter notes a second, and the default division is one quarter.
            expectWithinAbsoluteError(straight, 2.0f, 1.0e-5f, "a 1/4 cycle at 120 BPM was not 2 Hz");
            expectWithinAbsoluteError(dotted, straight / 1.5f, 1.0e-5f, "a dotted cycle was not 1.5x as long");
            expectWithinAbsoluteError(triplet, straight * 1.5f, 1.0e-5f, "a triplet cycle was not 2/3 as long");

            // A tempo the host never reported falls back rather than dividing by zero, which is what
            // makes the return value safe to divide a duration by without a guard.
            expect(LfoTiming::cyclesPerSecond(LfoTimebase::Beat, 0.0f, 0, 0.0) > 0.0f,
                   "a zero tempo did not fall back to a usable rate");
        }

        beginTest("Transport phase depends only on the bar position, not on how many chunks preceded it");
        {
            // The property the transport-locked null baseline rests on: a render started at bar two
            // has to sound like the same bar two a longer render reaches, or a fixture is only true
            // for the render length it was recorded at.
            const auto phaseAt = [](const double ppq, const int chunksFirst)
            {
                Fixture fixture;
                fixture.setTimebase(LfoTimebase::Beat);
                fixture.setTrigger(LfoTrigger::Transport);
                fixture.setDivision(DomainStateConfigs::lfo1DivisionDefault);

                ModulationContext context;
                context.isPlaying = true;

                // Some arbitrary history first, at a DIFFERENT bar position, so anything that
                // accumulated rather than recomputed would show up as a divergence below.
                context.ppqPosition = 0.375;
                fixture.run(chunksFirst, chunk, context);

                context.ppqPosition = ppq;
                fixture.run(1, chunk, context);

                return fixture.lfo.getPhase(0);
            };

            expectWithinAbsoluteError(phaseAt(2.25, 1), phaseAt(2.25, 97), 1.0e-6f,
                                      "the transport phase depended on how many chunks came before it");

            // Two positions a quarter apart on a 1/4 division are the same point in the cycle, which
            // is what "locked to the timeline" means.
            expectWithinAbsoluteError(phaseAt(2.25, 5), phaseAt(7.25, 5), 1.0e-6f,
                                      "two bar positions a whole number of cycles apart differed");
        }

        beginTest("advance(), noteOn() and valueFor() allocate nothing");
        {
            Fixture fixture;
            fixture.setTimebase(LfoTimebase::Hertz);
            fixture.setTrigger(LfoTrigger::Note);
            fixture.setRateHz(5.0f);

            // Advanced once outside the counter, so the curve's first load -- which happens on the
            // first advance after a version change, not on every one -- is not attributed to the
            // steady state being measured.
            fixture.lfo.advance(chunk, {});

            int allocations = 0;

            {
                // Read into a local inside the scope and asserted outside it: expect() itself builds
                // juce::Strings, which the counter would otherwise attribute to the code under test.
                AllocationCounting::ScopedCounter counter;

                for (int voice = 0; voice < Constants::maxVoices; ++voice)
                    fixture.lfo.noteOn(voice);

                float sink = 0.0f;

                for (int i = 0; i < 500; ++i)
                {
                    fixture.lfo.advance(chunk, {});
                    sink += fixture.lfo.valueFor(i % Constants::maxVoices);
                }

                fixture.lfo.noteOff(0);
                juce::ignoreUnused(sink);

                allocations = counter.getCount();
            }

            expectEquals(allocations, 0, "an audio-thread call allocated");
        }
    }
};

static LfoOscillatorTests lfoOscillatorTests;
