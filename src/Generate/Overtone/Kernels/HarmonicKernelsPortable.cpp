/*
  ==============================================================================

    HarmonicKernelsPortable.cpp
    Created: 5 Dec 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Generate/Overtone/Kernels/HarmonicKernels.h"

#include <cmath>

namespace HarmonicKernels
{
    /** Taylor terms of sin(2 pi x) / x in x^2, as the SSE2 and AVX2 kernels'. */
    static constexpr double sineTerms[5] { 6.283185307179586, -41.34170224039976, 81.60524927607504, -76.70585975306136, 42.05869394489765 };

    /** Harmonics stepped side by side, so the compiler can fill a register and hide one multiply's latency behind another. */
    static constexpr int lanes = 4;

    void renderPortable(const double* coefficients, double* lastSamples, double* secondLastSamples,
                        const float* volumes, const int harmonicCount, double* output, const int numSamples) noexcept
    {
        double sums[maxSamples] {};
        int h = 0;

        for (; h + lanes <= harmonicCount; h += lanes)
        {
            double coefficient[lanes], volume[lanes], last[lanes], secondLast[lanes];

            for (int lane = 0; lane < lanes; ++lane)
            {
                coefficient[lane] = coefficients[h + lane];
                volume[lane] = (double) volumes[h + lane];
                last[lane] = lastSamples[h + lane];
                secondLast[lane] = secondLastSamples[h + lane];
            }

            for (int s = 0; s < numSamples; ++s)
            {
                double sum = 0.0;

                for (int lane = 0; lane < lanes; ++lane)
                {
                    const double next = coefficient[lane] * last[lane] - secondLast[lane];
                    secondLast[lane] = last[lane];
                    last[lane] = next;
                    sum += next * volume[lane];
                }

                sums[s] += sum;
            }

            for (int lane = 0; lane < lanes; ++lane)
            {
                lastSamples[h + lane] = last[lane];
                secondLastSamples[h + lane] = secondLast[lane];
            }
        }

        for (; h < harmonicCount; ++h)
        {
            const double coefficient = coefficients[h];
            const double volume = (double) volumes[h];

            double last = lastSamples[h];
            double secondLast = secondLastSamples[h];

            for (int s = 0; s < numSamples; ++s)
            {
                const double next = coefficient * last - secondLast;
                secondLast = last;
                last = next;
                sums[s] += next * volume;
            }

            lastSamples[h] = last;
            secondLastSamples[h] = secondLast;
        }

        for (int s = 0; s < numSamples; ++s)
            output[s] = sums[s];
    }

    /** sin(2 pi cycles) by the odd polynomial every kernel shares, for |cycles| below 2^31. */
    static double sineOfCycles(double cycles) noexcept
    {
        cycles -= std::nearbyint(cycles);

        // Folded into -1/4..1/4, where sin(2 pi (1/2 - x)) = sin(2 pi x).
        const double x = std::abs(cycles) > 0.25 ? std::copysign(0.5, cycles) - cycles : cycles;
        const double u = x * x;

        double p = sineTerms[4];

        for (int term = 3; term >= 0; --term)
            p = p * u + sineTerms[term];

        return p * x;
    }

    void renderModulatedPortable(const float* volumes, const float* ratios, const double* increments, double* phases,
                                 const int harmonicCount, const double* phaseOffset, double* output, const int numSamples) noexcept
    {
        for (int s = 0; s < numSamples; ++s)
            output[s] = 0.0;

        for (int h = 0; h < harmonicCount; ++h)
        {
            const double volume = (double) volumes[h];
            const double ratio = (double) ratios[h];
            const double increment = increments[h];

            double phase = phases[h] - std::floor(phases[h]);

            for (int s = 0; s < numSamples; ++s)
            {
                output[s] += sineOfCycles(phase + ratio * phaseOffset[s]) * volume;
                phase += increment;
            }

            phases[h] = phase;
        }
    }
}
