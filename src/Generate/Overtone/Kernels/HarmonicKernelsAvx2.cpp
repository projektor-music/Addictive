/*
  ==============================================================================

    HarmonicKernelsAvx2.cpp
    Created: 6 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

// Compiled with /arch:AVX2, so it includes nothing but the kernel header and the intrinsics: any
// inline function from another header could be emitted here as AVX2 code and linked everywhere.
#include "Generate/Overtone/Kernels/HarmonicKernels.h"

#if HARMONIC_KERNELS_X64

#include <immintrin.h>

namespace HarmonicKernels
{
    /** Taylor terms of sin(2 pi x) / x in x^2, as the SSE2 kernel's. */
    static constexpr double sineTerms[5] { 6.283185307179586, -41.34170224039976, 81.60524927607504, -76.70585975306136, 42.05869394489765 };

    void renderAvx2Fma(const double* coefficients, double* lastSamples, double* secondLastSamples,
                       const float* volumes, int harmonicCount, double* output, int numSamples) noexcept
    {
        __m256d accumulators[maxSamples];
        double tail[maxSamples];

        for (int s = 0; s < numSamples; ++s)
        {
            accumulators[s] = _mm256_setzero_pd();
            tail[s] = 0.0;
        }

        int h = 0;

        // Two independent groups per pass, so one group's four-cycle FMA latency hides behind the other's.
        for (; h + 8 <= harmonicCount; h += 8)
        {
            const __m256d coefficientA = _mm256_loadu_pd(coefficients + h);
            const __m256d coefficientB = _mm256_loadu_pd(coefficients + h + 4);
            const __m256d volumeA = _mm256_cvtps_pd(_mm_loadu_ps(volumes + h));
            const __m256d volumeB = _mm256_cvtps_pd(_mm_loadu_ps(volumes + h + 4));

            __m256d lastA = _mm256_loadu_pd(lastSamples + h);
            __m256d lastB = _mm256_loadu_pd(lastSamples + h + 4);
            __m256d secondLastA = _mm256_loadu_pd(secondLastSamples + h);
            __m256d secondLastB = _mm256_loadu_pd(secondLastSamples + h + 4);

            for (int s = 0; s < numSamples; ++s)
            {
                const __m256d nextA = _mm256_fmsub_pd(coefficientA, lastA, secondLastA);
                const __m256d nextB = _mm256_fmsub_pd(coefficientB, lastB, secondLastB);
                secondLastA = lastA;
                lastA = nextA;
                secondLastB = lastB;
                lastB = nextB;

                accumulators[s] = _mm256_add_pd(accumulators[s],
                                                _mm256_fmadd_pd(nextA, volumeA, _mm256_mul_pd(nextB, volumeB)));
            }

            _mm256_storeu_pd(lastSamples + h, lastA);
            _mm256_storeu_pd(lastSamples + h + 4, lastB);
            _mm256_storeu_pd(secondLastSamples + h, secondLastA);
            _mm256_storeu_pd(secondLastSamples + h + 4, secondLastB);
        }

        if (harmonicCount - h >= 4)
        {
            const __m256d coefficient = _mm256_loadu_pd(coefficients + h);
            const __m256d volume = _mm256_cvtps_pd(_mm_loadu_ps(volumes + h));

            __m256d last = _mm256_loadu_pd(lastSamples + h);
            __m256d secondLast = _mm256_loadu_pd(secondLastSamples + h);

            for (int s = 0; s < numSamples; ++s)
            {
                const __m256d next = _mm256_fmsub_pd(coefficient, last, secondLast);
                secondLast = last;
                last = next;

                accumulators[s] = _mm256_fmadd_pd(next, volume, accumulators[s]);
            }

            _mm256_storeu_pd(lastSamples + h, last);
            _mm256_storeu_pd(secondLastSamples + h, secondLast);

            h += 4;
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

                tail[s] += next * volume;
            }

            lastSamples[h] = last;
            secondLastSamples[h] = secondLast;
        }

        for (int s = 0; s < numSamples; ++s)
        {
            const __m128d halves = _mm_add_pd(_mm256_castpd256_pd128(accumulators[s]),
                                              _mm256_extractf128_pd(accumulators[s], 1));
            const __m128d sum = _mm_add_sd(halves, _mm_unpackhi_pd(halves, halves));

            output[s] = _mm_cvtsd_f64(sum) + tail[s];
        }
    }

    /** sin(2 pi cycles) by the odd polynomial both kernels share. */
    static __m256d sineOfCycles(__m256d cycles) noexcept
    {
        cycles = _mm256_sub_pd(cycles, _mm256_round_pd(cycles, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC));

        // Folded into -1/4..1/4, where sin(2 pi (1/2 - x)) = sin(2 pi x).
        const __m256d signBit = _mm256_set1_pd(-0.0);
        const __m256d half = _mm256_or_pd(_mm256_and_pd(cycles, signBit), _mm256_set1_pd(0.5));
        const __m256d outer = _mm256_cmp_pd(_mm256_andnot_pd(signBit, cycles), _mm256_set1_pd(0.25), _CMP_GT_OQ);
        const __m256d x = _mm256_blendv_pd(cycles, _mm256_sub_pd(half, cycles), outer);
        const __m256d u = _mm256_mul_pd(x, x);

        __m256d p = _mm256_set1_pd(sineTerms[4]);

        for (int term = 3; term >= 0; --term)
            p = _mm256_fmadd_pd(p, u, _mm256_set1_pd(sineTerms[term]));

        return _mm256_mul_pd(p, x);
    }

    void renderModulatedAvx2(const float* volumes, const float* ratios, const double* increments, double* phases,
                             const int harmonicCount, const double* phaseOffset, double* output, const int numSamples) noexcept
    {
        for (int s = 0; s < numSamples; ++s)
            output[s] = 0.0;

        for (int h = 0; h < harmonicCount; h += 4)
        {
            // The last harmonics run in the low lanes, with the rest at zero volume.
            const int lanes = harmonicCount - h < 4 ? harmonicCount - h : 4;

            double volumeLanes[4] = {}, ratioLanes[4] = {}, incrementLanes[4] = {}, phaseLanes[4] = {};

            for (int lane = 0; lane < lanes; ++lane)
            {
                volumeLanes[lane] = (double) volumes[h + lane];
                ratioLanes[lane] = (double) ratios[h + lane];
                incrementLanes[lane] = increments[h + lane];
                phaseLanes[lane] = phases[h + lane];
            }

            const __m256d volume = _mm256_loadu_pd(volumeLanes);
            const __m256d ratio = _mm256_loadu_pd(ratioLanes);
            const __m256d increment = _mm256_loadu_pd(incrementLanes);

            __m256d phase = _mm256_loadu_pd(phaseLanes);
            phase = _mm256_sub_pd(phase, _mm256_floor_pd(phase));

            for (int s = 0; s < numSamples; ++s)
            {
                const __m256d cycles = _mm256_fmadd_pd(ratio, _mm256_set1_pd(phaseOffset[s]), phase);
                const __m256d sum = _mm256_mul_pd(sineOfCycles(cycles), volume);
                const __m128d halves = _mm_add_pd(_mm256_castpd256_pd128(sum), _mm256_extractf128_pd(sum, 1));

                output[s] += _mm_cvtsd_f64(_mm_add_sd(halves, _mm_unpackhi_pd(halves, halves)));
                phase = _mm256_add_pd(phase, increment);
            }

            _mm256_storeu_pd(phaseLanes, phase);

            for (int lane = 0; lane < lanes; ++lane)
                phases[h + lane] = phaseLanes[lane];
        }
    }
}

#endif
