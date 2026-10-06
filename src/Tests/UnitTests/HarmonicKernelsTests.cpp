/*
  ==============================================================================

    HarmonicKernelsTests.cpp
    Created: 6 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Generate/Overtone/Kernels/HarmonicKernels.h"

#include <array>
#include <cmath>

//==============================================================================

namespace
{
    constexpr int stateWidth = 512;
    constexpr double sentinel = 12345.0;

    /** One voice's recurrence state, wider than any harmonic count the test asks for. */
    struct KernelState
    {
        std::array<double, stateWidth> coefficients {};
        std::array<double, stateWidth> last {};
        std::array<double, stateWidth> secondLast {};
        std::array<float, stateWidth> volumes {};
    };

    /** The plain sample-outer, harmonic-inner loop every kernel must agree with to rounding. */
    void reference(const double* coefficients, double* lastSamples, double* secondLastSamples,
                   const float* volumes, int harmonicCount, double* output, int numSamples) noexcept
    {
        for (int s = 0; s < numSamples; ++s)
        {
            double sum = 0.0;

            for (int h = 0; h < harmonicCount; ++h)
            {
                const double y = coefficients[h] * lastSamples[h] - secondLastSamples[h];
                secondLastSamples[h] = lastSamples[h];
                lastSamples[h] = y;
                sum += y * volumes[h];
            }

            output[s] = sum;
        }
    }

    /**
        Fills every harmonic below `count` with a running sinusoid at a random angle and phase, and
        every harmonic at or above it with the sentinel.
    */
    KernelState makeState(juce::Random& random, int count)
    {
        KernelState state;

        for (int h = 0; h < stateWidth; ++h)
        {
            if (h >= count)
            {
                state.coefficients[(size_t) h] = sentinel;
                state.last[(size_t) h] = sentinel;
                state.secondLast[(size_t) h] = sentinel;
                state.volumes[(size_t) h] = (float) sentinel;
                continue;
            }

            const double theta = 0.01 + random.nextDouble() * (3.13 - 0.01);
            const double phi = random.nextDouble() * juce::MathConstants<double>::twoPi;

            state.coefficients[(size_t) h] = 2.0 * std::cos(theta);
            state.last[(size_t) h] = std::sin(phi);
            state.secondLast[(size_t) h] = std::sin(phi - theta);
            state.volumes[(size_t) h] = random.nextFloat();
        }

        return state;
    }
}

/**
    Holds both SIMD harmonic kernels to the scalar recurrence they replace, and select() to the CPU
    flags it reads.

    The only thing that runs the SSE2 kernel on a machine with AVX2, since the engine always picks
    the faster one there. Harmonic counts straddle every register width and unroll boundary, and the
    sentinels catch a kernel that reads or writes past its harmonic count or its sample count.

    Not covered: speed, which the benchmark measures.
*/
class HarmonicKernelsTests : public juce::UnitTest
{
public:
    HarmonicKernelsTests() : juce::UnitTest("Harmonic kernels", "Generate") {}

    void runTest() override
    {
        beginTest("SSE2 matches the scalar reference");
        checkAgainstReference(HarmonicKernels::renderSse2);

        beginTest("AVX2+FMA matches the scalar reference");
        if (cpuHasAvx2Fma())
            checkAgainstReference(HarmonicKernels::renderAvx2Fma);
        else
            logMessage("AVX2+FMA not available on this CPU; skipped");

        beginTest("select() picks AVX2+FMA exactly when the CPU has both");
        {
            const auto selection = HarmonicKernels::select();

            if (cpuHasAvx2Fma())
            {
                expect(selection.render == HarmonicKernels::renderAvx2Fma);
                expectEquals(juce::String(selection.name), juce::String("AVX2+FMA"));
            }
            else
            {
                expect(selection.render == HarmonicKernels::renderSse2);
                expectEquals(juce::String(selection.name), juce::String("SSE2"));
            }
        }
    }

private:
    /** Whether this CPU can run renderAvx2Fma. */
    static bool cpuHasAvx2Fma() { return juce::SystemStats::hasAVX2() && juce::SystemStats::hasFMA3(); }

    /** Runs `kernel` and the reference on copies of one state over every count/length pair. */
    void checkAgainstReference(HarmonicKernels::Function kernel)
    {
        constexpr double tolerance = 1e-9;
        constexpr std::array<int, 15> counts { 0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 100, 511, 512 };
        constexpr std::array<int, 4> lengths { 0, 1, 5, HarmonicKernels::maxSamples };

        juce::Random random(20261006);

        for (const int count : counts)
        {
            for (const int length : lengths)
            {
                const KernelState initial = makeState(random, count);
                KernelState expected = initial;
                KernelState actual = initial;

                std::array<double, HarmonicKernels::maxSamples> expectedOutput {};
                std::array<double, HarmonicKernels::maxSamples> actualOutput {};
                expectedOutput.fill(sentinel);
                actualOutput.fill(sentinel);

                reference(expected.coefficients.data(), expected.last.data(), expected.secondLast.data(),
                          expected.volumes.data(), count, expectedOutput.data(), length);
                kernel(actual.coefficients.data(), actual.last.data(), actual.secondLast.data(),
                       actual.volumes.data(), count, actualOutput.data(), length);

                const juce::String where = "count " + juce::String(count) + ", length " + juce::String(length);

                bool outputMatches = true;
                bool outputTailUntouched = true;

                for (int s = 0; s < HarmonicKernels::maxSamples; ++s)
                {
                    if (s < length)
                        outputMatches = outputMatches
                                     && std::abs(actualOutput[(size_t) s] - expectedOutput[(size_t) s]) <= tolerance;
                    else
                        outputTailUntouched = outputTailUntouched && actualOutput[(size_t) s] == sentinel;
                }

                bool stateMatches = true;
                bool stateTailUntouched = true;

                for (int h = 0; h < stateWidth; ++h)
                {
                    const auto i = (size_t) h;

                    if (h < count)
                        stateMatches = stateMatches
                                    && std::abs(actual.last[i] - expected.last[i]) <= tolerance
                                    && std::abs(actual.secondLast[i] - expected.secondLast[i]) <= tolerance;
                    else
                        stateTailUntouched = stateTailUntouched
                                          && actual.last[i] == sentinel
                                          && actual.secondLast[i] == sentinel;
                }

                expect(outputMatches, "output differs from the reference, " + where);
                expect(outputTailUntouched, "output written past numSamples, " + where);
                expect(stateMatches, "final recurrence state differs from the reference, " + where);
                expect(stateTailUntouched, "state written past harmonicCount, " + where);
            }
        }
    }
};

static HarmonicKernelsTests harmonicKernelsTests;
