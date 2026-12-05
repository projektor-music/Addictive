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

/** 1 where the SSE2 and AVX2 kernels exist (x64), 0 elsewhere, such as an arm64 Mac. */
#if defined(__x86_64__) || defined(_M_X64)
 #define HARMONIC_KERNELS_X64 1
#else
 #define HARMONIC_KERNELS_X64 0
#endif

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

    /**
        One voice's sum with every harmonic's phase offset per sample.

        Each sample, harmonic h outputs volumes[h] * sin(2 pi * (phases[h] + ratios[h] * phaseOffset[n])), then
        phases[h] += increments[h]; `phases` is wrapped to 0..1 on the way in and left wherever it stepped to.
        Sine is a polynomial accurate to -100 dB; output agrees across CPUs to rounding.
        The limits are `Function`'s, and |phases[h] + ratios[h] * phaseOffset[n]| stays below 2^31.
    */
    using ModulatedFunction = void (*)(const float* volumes, const float* ratios, const double* increments, double* phases,
                                       int harmonicCount, const double* phaseOffset, double* output, int numSamples) noexcept;

    /** Plain C++ the compiler vectorizes for whatever CPU it targets; the kernel on every CPU but x64. */
    void renderPortable(const double* coefficients, double* lastSamples, double* secondLastSamples,
                        const float* volumes, int harmonicCount, double* output, int numSamples) noexcept;

    /** ModulatedFunction in plain C++; the modulated kernel on every CPU but x64. */
    void renderModulatedPortable(const float* volumes, const float* ratios, const double* increments, double* phases,
                                 int harmonicCount, const double* phaseOffset, double* output, int numSamples) noexcept;

#if HARMONIC_KERNELS_X64
    /** Two harmonics per register. Runs on every x64 CPU. */
    void renderSse2(const double* coefficients, double* lastSamples, double* secondLastSamples,
                    const float* volumes, int harmonicCount, double* output, int numSamples) noexcept;

    /** Four harmonics per register, with fused multiply-add. Calling it on a CPU without AVX2 and FMA3 crashes. */
    void renderAvx2Fma(const double* coefficients, double* lastSamples, double* secondLastSamples,
                       const float* volumes, int harmonicCount, double* output, int numSamples) noexcept;

    /** ModulatedFunction at two harmonics per register. */
    void renderModulatedSse2(const float* volumes, const float* ratios, const double* increments, double* phases,
                             int harmonicCount, const double* phaseOffset, double* output, int numSamples) noexcept;

    /** ModulatedFunction at four harmonics per register. Calling it on a CPU without AVX2 and FMA3 crashes. */
    void renderModulatedAvx2(const float* volumes, const float* ratios, const double* increments, double* phases,
                             int harmonicCount, const double* phaseOffset, double* output, int numSamples) noexcept;
#endif

    /** renderModulatedAvx2 when the CPU has both AVX2 and FMA3, otherwise renderModulatedSse2; renderModulatedPortable off x64. */
    [[nodiscard]] ModulatedFunction selectModulated() noexcept;

    /** A kernel and its display name. */
    struct Selection
    {
        Function render = nullptr;
        const char* name = "";
    };

    /** renderAvx2Fma ("AVX2+FMA") when the CPU has both AVX2 and FMA3, otherwise renderSse2 ("SSE2"); renderPortable ("Portable") off x64. */
    Selection select() noexcept;
}
