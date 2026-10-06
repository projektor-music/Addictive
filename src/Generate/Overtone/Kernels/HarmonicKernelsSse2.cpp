/*
  ==============================================================================

    HarmonicKernelsSse2.cpp
    Created: 6 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Generate/Overtone/Kernels/HarmonicKernels.h"

#include <emmintrin.h>

namespace HarmonicKernels
{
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
}
