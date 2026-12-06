/*
  ==============================================================================

    DistortionShapers.h
    Created: 17 Oct 2026 1:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"

//==============================================================================
/** The distortion's memoryless curves; `c` is Character as 0..1. Pure and audio-thread safe. */
class DistortionShapers
{
public:
    /** Nothing to construct: this type is a named scope for pure functions, not an object. */
    DistortionShapers() = delete;

    /** Positive half tanh(x); negative half a p = 6 soft clip of kx over k, k = 1.5 + 1.5c, so it clips harder and lower and is uneven at every character. */
    [[nodiscard]] static float tube(float x, float c) noexcept;

    /** (2/pi) atan(x (1 + c)): Tape's static half; its hysteresis lives in the effect. */
    [[nodiscard]] static float tapeStatic(float x, float c) noexcept;

    /** Positive 1 - e^(-x(1 + 3c)); negative -0.3 (1 - e^x): a sharp asymmetric bite. */
    [[nodiscard]] static float diode(float x, float c) noexcept;

    /** v / (1 + v^4)^(1/4) with v = x (1 + 4c): Distortion's op-amp clip before its tone filter. */
    [[nodiscard]] static float opAmp(float x, float c) noexcept;

    /** sign(x) (1 - e^(-4|x|)): Fuzz's static half; its gate lives in the effect. */
    [[nodiscard]] static float fuzzStatic(float x) noexcept;

    /** x / (1 + |x|^p)^(1/p), p = 1 + 7c: soft at 0, nearly hard at 1. */
    [[nodiscard]] static float softClip(float x, float c) noexcept;

    /** A pure clip at c = 0.5; below it a quadratic knee of half-width 0.5 (1 - 2c), above it the ceiling folds back by up to c - 0.5 every unit past one. */
    [[nodiscard]] static float hardClip(float x, float c) noexcept;

    /** A hard positive clip at 1 against a soft negative one at -a, a = 0.5 - 0.3c: uneven at every character and zero at rest. */
    [[nodiscard]] static float asymmetric(float x, float c) noexcept;

    /** tanh(c |x| + (1 - c) max(x, 0)): half-wave at 0, full-wave at 1. */
    [[nodiscard]] static float rectify(float x, float c) noexcept;

    /** A triangle fold into -1..1 of v = x + (c - 0.5): 4 |t - floor(t + 0.5)| - 1, t = (v + 1) / 4. */
    [[nodiscard]] static float wavefold(float x, float c) noexcept;

    /** sin((pi / 2) (x + (c - 0.5))). */
    [[nodiscard]] static float sineFold(float x, float c) noexcept;

    /** The mode's static curve, the one the Visualizer draws: Tape, Overdrive and Fuzz without their memory, and without the level shift and drive filters. */
    [[nodiscard]] static float staticCurve(DistortionMode mode, float x, float c) noexcept;

    /** The share of its own level envelope `mode` subtracts from the driven signal before its curve: Tube 0.25, Diode 0.1, Fuzz 0.5, Asymmetric 0.15 + 0.35c, every other mode 0. */
    [[nodiscard]] static float levelShift(DistortionMode mode, float c) noexcept;
};
