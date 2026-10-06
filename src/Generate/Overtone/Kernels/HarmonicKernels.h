/*
  ==============================================================================

    HarmonicKernels.h
    Created: 6 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

// Deliberately without <JuceHeader.h>: HarmonicKernelsAvx2.cpp includes this under /arch:AVX2, and
// any inline function pulled in there could be emitted as AVX2 code the linker then hands to every
// other file, crashing CPUs without AVX2.

namespace HarmonicKernels
{
    /** The longest segment a kernel accepts, which sizes its accumulator on the stack. */
    inline constexpr int maxSamples = 32;

    /**
        Steps `harmonicCount` two-pole recurrences `numSamples` times and overwrites output[s] with
        the volume-weighted sum of every harmonic at step s.

        Per harmonic h and step: y = coefficients[h] * lastSamples[h] - secondLastSamples[h], then
        secondLastSamples[h] = lastSamples[h] and lastSamples[h] = y, contributing y * volumes[h].
        Summation order is unspecified, so two kernels agree to rounding, not bit for bit.

        `numSamples` is 0..maxSamples and `harmonicCount` is non-negative; harmonics at or above
        `harmonicCount` are neither read nor written. No pointer needs any alignment. Real-time
        safe: no allocation, no locks.
    */
    using Function = void (*)(const double* coefficients,
                              double* lastSamples,
                              double* secondLastSamples,
                              const float* volumes,
                              int harmonicCount,
                              double* output,
                              int numSamples) noexcept;

    /** Two harmonics per register. Runs on every x64 CPU. */
    void renderSse2(const double* coefficients, double* lastSamples, double* secondLastSamples,
                    const float* volumes, int harmonicCount, double* output, int numSamples) noexcept;

    /** Four harmonics per register, with fused multiply-add. Calling it on a CPU without AVX2 and FMA3 crashes. */
    void renderAvx2Fma(const double* coefficients, double* lastSamples, double* secondLastSamples,
                       const float* volumes, int harmonicCount, double* output, int numSamples) noexcept;

    /** A kernel and its display name. */
    struct Selection
    {
        Function render = nullptr;
        const char* name = "";
    };

    /** renderAvx2Fma ("AVX2+FMA") when the CPU has both AVX2 and FMA3, otherwise renderSse2 ("SSE2"). */
    Selection select() noexcept;
}
