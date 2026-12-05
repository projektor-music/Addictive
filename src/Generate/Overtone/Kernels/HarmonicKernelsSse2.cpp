/*
  ==============================================================================

    HarmonicKernelsSse2.cpp
    Created: 6 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Generate/Overtone/Kernels/HarmonicKernels.h"

#if HARMONIC_KERNELS_X64

#include <emmintrin.h>

#include <cmath>

namespace HarmonicKernels
{
    /** Taylor terms of sin(2 pi x) / x in x^2, as the AVX2 kernel's. */
    static constexpr double sineTerms[5] { 6.283185307179586, -41.34170224039976, 81.60524927607504, -76.70585975306136, 42.05869394489765 };

    /** Widens two consecutive floats to a register of two doubles, without reading past them. */
    static __m128d loadTwoVolumes(const float* volumes) noexcept
    {
        return _mm_cvtps_pd(_mm_castpd_ps(_mm_load_sd(reinterpret_cast<const double*>(volumes))));
    }

    void renderSse2(const double* coefficients, double* lastSamples, double* secondLastSamples,
                    const float* volumes, int harmonicCount, double* output, int numSamples) noexcept
    {
        __m128d accumulators[maxSamples];
        double tail[maxSamples];

        for (int s = 0; s < numSamples; ++s)
        {
            accumulators[s] = _mm_setzero_pd();
            tail[s] = 0.0;
        }

        int h = 0;

        // Two independent groups per pass, so one group's multiply latency hides behind the other's.
        for (; h + 4 <= harmonicCount; h += 4)
        {
            const __m128d coefficientA = _mm_loadu_pd(coefficients + h);
            const __m128d coefficientB = _mm_loadu_pd(coefficients + h + 2);
            const __m128d volumeA = loadTwoVolumes(volumes + h);
            const __m128d volumeB = loadTwoVolumes(volumes + h + 2);

            __m128d lastA = _mm_loadu_pd(lastSamples + h);
            __m128d lastB = _mm_loadu_pd(lastSamples + h + 2);
            __m128d secondLastA = _mm_loadu_pd(secondLastSamples + h);
            __m128d secondLastB = _mm_loadu_pd(secondLastSamples + h + 2);

            for (int s = 0; s < numSamples; ++s)
            {
                const __m128d nextA = _mm_sub_pd(_mm_mul_pd(coefficientA, lastA), secondLastA);
                const __m128d nextB = _mm_sub_pd(_mm_mul_pd(coefficientB, lastB), secondLastB);
                secondLastA = lastA;
                lastA = nextA;
                secondLastB = lastB;
                lastB = nextB;

                accumulators[s] = _mm_add_pd(accumulators[s],
                                             _mm_add_pd(_mm_mul_pd(nextA, volumeA), _mm_mul_pd(nextB, volumeB)));
            }

            _mm_storeu_pd(lastSamples + h, lastA);
            _mm_storeu_pd(lastSamples + h + 2, lastB);
            _mm_storeu_pd(secondLastSamples + h, secondLastA);
            _mm_storeu_pd(secondLastSamples + h + 2, secondLastB);
        }

        if (harmonicCount - h >= 2)
        {
            const __m128d coefficient = _mm_loadu_pd(coefficients + h);
            const __m128d volume = loadTwoVolumes(volumes + h);

            __m128d last = _mm_loadu_pd(lastSamples + h);
            __m128d secondLast = _mm_loadu_pd(secondLastSamples + h);

            for (int s = 0; s < numSamples; ++s)
            {
                const __m128d next = _mm_sub_pd(_mm_mul_pd(coefficient, last), secondLast);
                secondLast = last;
                last = next;

                accumulators[s] = _mm_add_pd(accumulators[s], _mm_mul_pd(next, volume));
            }

            _mm_storeu_pd(lastSamples + h, last);
            _mm_storeu_pd(secondLastSamples + h, secondLast);

            h += 2;
        }

        if (h < harmonicCount)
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

                tail[s] += next * volume;
            }

            lastSamples[h] = last;
            secondLastSamples[h] = secondLast;
        }

        for (int s = 0; s < numSamples; ++s)
        {
            const __m128d sum = _mm_add_sd(accumulators[s], _mm_unpackhi_pd(accumulators[s], accumulators[s]));

            output[s] = _mm_cvtsd_f64(sum) + tail[s];
        }
    }

    /** sin(2 pi cycles) by the odd polynomial both kernels share, for |cycles| below 2^31. */
    static __m128d sineOfCycles(__m128d cycles) noexcept
    {
        cycles = _mm_sub_pd(cycles, _mm_cvtepi32_pd(_mm_cvtpd_epi32(cycles)));

        // Folded into -1/4..1/4, where sin(2 pi (1/2 - x)) = sin(2 pi x).
        const __m128d signBit = _mm_set1_pd(-0.0);
        const __m128d half = _mm_or_pd(_mm_and_pd(cycles, signBit), _mm_set1_pd(0.5));
        const __m128d outer = _mm_cmpgt_pd(_mm_andnot_pd(signBit, cycles), _mm_set1_pd(0.25));
        const __m128d x = _mm_or_pd(_mm_and_pd(outer, _mm_sub_pd(half, cycles)), _mm_andnot_pd(outer, cycles));
        const __m128d u = _mm_mul_pd(x, x);

        __m128d p = _mm_set1_pd(sineTerms[4]);

        for (int term = 3; term >= 0; --term)
            p = _mm_add_pd(_mm_mul_pd(p, u), _mm_set1_pd(sineTerms[term]));

        return _mm_mul_pd(p, x);
    }

    void renderModulatedSse2(const float* volumes, const float* ratios, const double* increments, double* phases,
                             const int harmonicCount, const double* phaseOffset, double* output, const int numSamples) noexcept
    {
        for (int s = 0; s < numSamples; ++s)
            output[s] = 0.0;

        for (int h = 0; h < harmonicCount; h += 2)
        {
            // A last odd harmonic runs in the low lane, with the high lane at zero volume.
            const bool full = h + 1 < harmonicCount;

            const __m128d volume = _mm_set_pd(full ? (double) volumes[h + 1] : 0.0, (double) volumes[h]);
            const __m128d ratio = _mm_set_pd(full ? (double) ratios[h + 1] : 0.0, (double) ratios[h]);
            const __m128d increment = _mm_set_pd(full ? increments[h + 1] : 0.0, increments[h]);

            phases[h] -= std::floor(phases[h]);

            if (full)
                phases[h + 1] -= std::floor(phases[h + 1]);

            __m128d phase = _mm_set_pd(full ? phases[h + 1] : 0.0, phases[h]);

            for (int s = 0; s < numSamples; ++s)
            {
                const __m128d cycles = _mm_add_pd(phase, _mm_mul_pd(ratio, _mm_set1_pd(phaseOffset[s])));
                const __m128d sum = _mm_mul_pd(sineOfCycles(cycles), volume);

                output[s] += _mm_cvtsd_f64(sum) + _mm_cvtsd_f64(_mm_unpackhi_pd(sum, sum));
                phase = _mm_add_pd(phase, increment);
            }

            phases[h] = _mm_cvtsd_f64(phase);

            if (full)
                phases[h + 1] = _mm_cvtsd_f64(_mm_unpackhi_pd(phase, phase));
        }
    }
}

#endif
