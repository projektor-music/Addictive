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

#include <immintrin.h>

namespace HarmonicKernels
{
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
}
