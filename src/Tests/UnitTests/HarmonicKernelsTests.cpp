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
    Holds every harmonic kernel to the scalar recurrence it replaces, and select() to the CPU flags it
    reads.

    The only thing that runs the SSE2 or portable kernel on a machine with AVX2, since the engine
    always picks the fastest one there. Harmonic counts straddle every register width and unroll boundary, and the
    sentinels catch a kernel that reads or writes past its harmonic count or its sample count.

    Not covered: speed, which the benchmark measures.
*/
class HarmonicKernelsTests : public juce::UnitTest
{
public:
    HarmonicKernelsTests() : juce::UnitTest("Harmonic kernels", "Generate") {}

    /** Every harmonic count around the register widths, against std::sin to -100 dB, a ratio of 3 moving three times one of 1, and phases stepped by the segment. */
    void checkModulated(HarmonicKernels::ModulatedFunction render)
    {
        constexpr int width = 16, length = 32;
        const double limit = std::pow(10.0, -100.0 / 20.0);

        auto random = getRandom();

        for (int count : { 1, 2, 3, 4, 5, 7, 8, 9, 16 })
        {
            std::array<float, width> volumes {}, ratios {};
            std::array<double, width> increments {}, phases {}, expected {};
            std::array<double, length> offset {}, output {};

            for (int h = 0; h < count; ++h)
            {
                volumes[(size_t) h] = 1.0f / (float) count;
                ratios[(size_t) h] = (float) (h + 1);
                increments[(size_t) h] = 0.01 * (h + 1);
                phases[(size_t) h] = random.nextDouble();
                expected[(size_t) h] = phases[(size_t) h];
            }

            for (auto& value : offset)
                value = random.nextDouble() * 4.0 - 2.0;

            render(volumes.data(), ratios.data(), increments.data(), phases.data(), count, offset.data(), output.data(), length);

            double worst = 0.0;

            for (int s = 0; s < length; ++s)
            {
                double sum = 0.0;

                for (int h = 0; h < count; ++h)
                    sum += (double) volumes[(size_t) h]
                           * std::sin(juce::MathConstants<double>::twoPi
                                      * (expected[(size_t) h] + increments[(size_t) h] * s + (double) ratios[(size_t) h] * offset[(size_t) s]));

                worst = juce::jmax(worst, std::abs(sum - output[(size_t) s]));
            }

            expectLessThan(worst, limit);

            for (int h = 0; h < count; ++h)
                expectWithinAbsoluteError(phases[(size_t) h], expected[(size_t) h] + increments[(size_t) h] * length, 1.0e-9);
        }
    }

    void runTest() override
    {
        beginTest("the portable kernel matches the scalar reference");
        checkAgainstReference(HarmonicKernels::renderPortable);

        beginTest("the portable modulated kernel matches direct sines");
        checkModulated(HarmonicKernels::renderModulatedPortable);

#if HARMONIC_KERNELS_X64
        beginTest("SSE2 matches the scalar reference");
        checkAgainstReference(HarmonicKernels::renderSse2);

        beginTest("AVX2+FMA matches the scalar reference");
        if (cpuHasAvx2Fma())
            checkAgainstReference(HarmonicKernels::renderAvx2Fma);
        else
            logMessage("AVX2+FMA not available on this CPU; skipped");

        beginTest("SSE2's modulated kernel matches direct sines");
        checkModulated(HarmonicKernels::renderModulatedSse2);

        beginTest("AVX2's modulated kernel matches direct sines");
        if (cpuHasAvx2Fma())
            checkModulated(HarmonicKernels::renderModulatedAvx2);
        else
            logMessage("AVX2+FMA not available on this CPU; skipped");
#endif

        beginTest("a sine at PM gives the Bessel sidebands of index 5");
        {
            const auto render = HarmonicKernels::selectModulated();

            constexpr int blocks = 3000, length = 32;
            constexpr double carrier = 0.05, modulator = 0.005;

            const float volume = 1.0f, ratio = 1.0f;
            const double increment = carrier;
            double phase = 0.0;

            std::array<double, length> offset {}, output {};
            double carrierRe = 0.0, carrierIm = 0.0, sideRe = 0.0, sideIm = 0.0;

            for (int block = 0; block < blocks; ++block)
            {
                for (int s = 0; s < length; ++s)
                    offset[(size_t) s] = 5.0 / juce::MathConstants<double>::twoPi
                                         * std::sin(juce::MathConstants<double>::twoPi * modulator * (block * length + s));

                render(&volume, &ratio, &increment, &phase, 1, offset.data(), output.data(), length);

                for (int s = 0; s < length; ++s)
                {
                    const double n = juce::MathConstants<double>::twoPi * (block * length + s);

                    carrierRe += output[(size_t) s] * std::cos(n * carrier);
                    carrierIm += output[(size_t) s] * std::sin(n * carrier);
                    sideRe += output[(size_t) s] * std::cos(n * (carrier + modulator));
                    sideIm += output[(size_t) s] * std::sin(n * (carrier + modulator));
                }
            }

            // J1(5) / J0(5) in decibels.
            const double measured = 20.0 * std::log10(std::hypot(sideRe, sideIm) / std::hypot(carrierRe, carrierIm));

            expectWithinAbsoluteError(measured, 20.0 * std::log10(0.3275791 / 0.1775968), 0.5);
        }

        beginTest("select() picks AVX2+FMA exactly when the CPU has both");
        {
            const auto selection = HarmonicKernels::select();

#if ! HARMONIC_KERNELS_X64
            expect(selection.render == HarmonicKernels::renderPortable);
            expectEquals(juce::String(selection.name), juce::String("Portable"));
#else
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
#endif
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
