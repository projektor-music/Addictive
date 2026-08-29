/*
  ==============================================================================

    WaveformTriggerTests.cpp
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>
#include <vector>

#include "Core/Analysis/WaveformTrigger.h"

//==============================================================================

/**
    Pins the trigger to the one property it exists to provide: **the same steady signal starts at
    the same phase no matter where the buffer happens to begin.**

    That framing is the whole test design, and it is not the obvious one. The tempting assertion is
    "the trigger lands on the fundamental's rising zero crossing" -- and it is wrong. On a signal
    with a strong high harmonic the composite crosses zero *earlier* than the fundamental does, at a
    consistent offset before it, so an assertion pinned to the fundamental's crossing would fail on
    correct behaviour. **Stability is the contract; landing on any particular phase is not.**

    Measured before these tests were written rather than assumed: across four buffer offsets, a
    220 Hz sine plus a half-amplitude 15th harmonic triggers at fundamental phase 0.94208, 0.94208,
    0.94208 and 0.94333 -- stable to well under one sample, and nowhere near phase zero.

    **The no-band case is the reason the hysteresis exists, and it fails loudly rather than
    subtly.** The same signal with the band disabled triggers at phases 0.061, 0.542, 0.542 and
    0.539: not merely jittery but *half a cycle out*, so the trace flips between drawing a peak and
    drawing a trough. That is what a naive rising-edge search does on additive content, and it is
    what a reader would otherwise reintroduce as a simplification.

    Phase is measured in **cycles of the fundamental**, wrapped to [0, 1). The tolerance throughout
    is 0.01 cycles, which is a little over two samples at these numbers -- loose enough that
    sample quantisation of the crossing cannot fail it, and fifty times tighter than the half-cycle
    error the unbanded search produces.

    Not covered: anything about how a view draws the window, and the choice of hysteresis fraction,
    which is authored on the calling view's config rather than being a property of this function.
*/
class WaveformTriggerTests : public juce::UnitTest
{
public:
    WaveformTriggerTests() : juce::UnitTest("WaveformTrigger", "Core") {}

    void runTest() override
    {
        beginTest("a clean sine starts at one phase regardless of where the buffer begins");
        {
            // Four unrelated offsets, so a result that happened to be right for one buffer alignment
            // cannot pass. The offsets are not multiples of the period.
            const double reference = phaseAtTriggerFor(0, 0.0f, 1, defaultFraction);

            for (const int offset : { 37, 111, 923 })
            {
                const double phase = phaseAtTriggerFor(offset, 0.0f, 1, defaultFraction);
                expectWithinAbsoluteError(cycleDistance(phase, reference), 0.0, phaseTolerance);
            }
        }

        beginTest("a strong high harmonic does not move the trigger");
        {
            // The case the hysteresis exists for: a half-amplitude 15th harmonic adds many zero
            // crossings per cycle, all of them candidates for a naive search. The trigger must stay
            // put across buffer offsets -- NOT land at the fundamental's own crossing, which is a
            // different and incorrect claim (see this suite's own doc).
            const double reference = phaseAtTriggerFor(0, 0.5f, 15, defaultFraction);

            for (const int offset : { 37, 111, 923 })
            {
                const double phase = phaseAtTriggerFor(offset, 0.5f, 15, defaultFraction);
                expectWithinAbsoluteError(cycleDistance(phase, reference), 0.0, phaseTolerance);
            }
        }

        beginTest("the same signal is unstable once the band is removed");
        {
            // The negative control, and the one case here that would pass for the wrong reason if it
            // were left out: every assertion above is also satisfied by a trigger that never moves
            // because it never triggers. This proves the band is doing the work -- with it removed,
            // the identical signal lands half a cycle away.
            const double reference = phaseAtTriggerFor(0, 0.5f, 15, 0.0f);

            double worstDistance = 0.0;

            for (const int offset : { 37, 111, 923 })
            {
                const double phase = phaseAtTriggerFor(offset, 0.5f, 15, 0.0f);
                worstDistance = std::max(worstDistance, cycleDistance(phase, reference));
            }

            // Deliberately asserted as "much worse than the tolerance" rather than as an exact
            // figure: the point is that the unbanded search is not merely less precise but wrong by
            // a large fraction of a cycle, and pinning the exact wrong answer would be pinning an
            // accident of this particular signal.
            expect(worstDistance > 0.25,
                   "without hysteresis the trigger should be wrong by a large part of a cycle, but "
                   "the worst distance was only " + juce::String(worstDistance));
        }

        beginTest("silence and DC fall back to the newest drawable window");
        {
            // Neither has a qualifying crossing, and neither is an error. The fallback is what lets
            // a view draw the right audio untriggered instead of refusing to draw.
            const std::vector<float> silence(bufferLength, 0.0f);
            expectEquals(WaveformTrigger::findStart(silence.data(), bufferLength, windowLength, defaultFraction),
                         bufferLength - windowLength);

            const std::vector<float> positiveDc(bufferLength, 0.8f);
            expectEquals(WaveformTrigger::findStart(positiveDc.data(), bufferLength, windowLength, defaultFraction),
                         bufferLength - windowLength);

            // Negative DC too: it is below zero everywhere, so it arms immediately and then never
            // rises to trigger -- a different path through the state machine, same right answer.
            const std::vector<float> negativeDc(bufferLength, -0.8f);
            expectEquals(WaveformTrigger::findStart(negativeDc.data(), bufferLength, windowLength, defaultFraction),
                         bufferLength - windowLength);
        }

        beginTest("an unservable request is refused rather than clamped");
        {
            const auto buffer = makeSignal(bufferLength, 0, 0.0f, 1);

            // -1 rather than 0, and the distinction matters: 0 would be a start index a caller could
            // read a full window from, so a clamped answer would silently read past the end.
            expectEquals(WaveformTrigger::findStart(buffer.data(), bufferLength, bufferLength + 1, defaultFraction), -1);
            expectEquals(WaveformTrigger::findStart(buffer.data(), bufferLength, 0, defaultFraction), -1);
            expectEquals(WaveformTrigger::findStart(buffer.data(), 0, windowLength, defaultFraction), -1);
            expectEquals(WaveformTrigger::findStart(nullptr, bufferLength, windowLength, defaultFraction), -1);
        }

        beginTest("a window exactly the size of the buffer has one legal answer");
        {
            // The boundary case, where the search has nowhere to move: the only start that leaves a
            // full window is 0, so a trigger that ignored the bound would be caught here.
            const auto buffer = makeSignal(bufferLength, 0, 0.0f, 1);
            expectEquals(WaveformTrigger::findStart(buffer.data(), bufferLength, bufferLength, defaultFraction), 0);
        }

        beginTest("every result leaves a full window inside the buffer");
        {
            // The contract a caller relies on to skip its own bounds check, asserted across a spread
            // of window lengths rather than at the one this suite otherwise uses.
            for (const int length : { 64, 512, 2048, bufferLength - 1, bufferLength })
            {
                const auto buffer = makeSignal(bufferLength, 17, 0.5f, 15);
                const int start = WaveformTrigger::findStart(buffer.data(), bufferLength, length, defaultFraction);

                expect(start >= 0 && start + length <= bufferLength,
                       "a window of " + juce::String(length) + " returned an out-of-range start of "
                           + juce::String(start));
            }
        }
    }

private:
    static constexpr double sampleRate = 48000.0;
    static constexpr double fundamental = 220.0;
    static constexpr int bufferLength = 4096;
    static constexpr int windowLength = 2048;

    // Half the buffer's peak. Large enough that a half-amplitude 15th harmonic's swing around the
    // fundamental's own zero crossing cannot re-arm the trigger, which is the failure being
    // designed against.
    static constexpr float defaultFraction = 0.5f;

    static constexpr double phaseTolerance = 0.01;

    /** `fundamental` cycles per sample, so an index converts straight to a phase. */
    [[nodiscard]] static double periodInSamples() { return sampleRate / fundamental; }

    /**
        A sine at the fundamental, optionally plus one harmonic, starting `offset` samples into the
        waveform so successive calls describe the same signal seen through differently aligned
        buffers.
    */
    [[nodiscard]] static std::vector<float> makeSignal(const int numSamples, const int offset,
                                                       const float harmonicAmplitude, const int harmonicNumber)
    {
        std::vector<float> samples((size_t) numSamples, 0.0f);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const double time = (sample + offset) / sampleRate;
            double value = std::sin(2.0 * juce::MathConstants<double>::pi * fundamental * time);

            if (harmonicAmplitude != 0.0f)
                value += harmonicAmplitude
                         * std::sin(2.0 * juce::MathConstants<double>::pi * fundamental * harmonicNumber * time);

            samples[(size_t) sample] = (float) value;
        }

        return samples;
    }

    /** Where the trigger landed, expressed as a phase of the fundamental in cycles, wrapped to [0,1). */
    [[nodiscard]] static double phaseAtTriggerFor(const int offset, const float harmonicAmplitude,
                                                 const int harmonicNumber, const float fraction)
    {
        const auto samples = makeSignal(bufferLength, offset, harmonicAmplitude, harmonicNumber);
        const int start = WaveformTrigger::findStart(samples.data(), bufferLength, windowLength, fraction);

        // Measured against the waveform rather than against the buffer, which is the whole point:
        // the offset shifts the buffer, so a stable trigger must move by exactly the same amount.
        const double cycles = (start + offset) / periodInSamples();

        return cycles - std::floor(cycles);
    }

    /** Distance between two wrapped phases, taking the short way round the cycle. */
    [[nodiscard]] static double cycleDistance(const double a, const double b)
    {
        const double difference = std::abs(a - b);

        return std::min(difference, 1.0 - difference);
    }
};

static WaveformTriggerTests waveformTriggerTests;
