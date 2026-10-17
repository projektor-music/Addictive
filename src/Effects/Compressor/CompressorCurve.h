/*
  ==============================================================================

    CompressorCurve.h
    Created: 17 Oct 2026 11:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"

//==============================================================================
/** The compressor's static curve and gain smoothing, as pure functions of their inputs; safe on any thread. */
class CompressorCurve
{
public:
    /** Nothing to construct: this type is a named scope for pure functions, not an object. */
    CompressorCurve() = delete;

    /** What the curve is set to, in dB and ratios. */
    struct Settings
    {
        CompressorMode mode = CompressorMode::Clean;
        float thresholdDb = -18.0f, ratio = 4.0f, kneeDb = 6.0f;
        float upThresholdDb = -40.0f, upRatio = 1.0f;
    };

    static constexpr float maxBoostDb = 24.0f;
    static constexpr float boostFadeTopDb = -80.0f, boostFadeBottomDb = -90.0f;

    /** The knee a mode actually uses: Glue at least 6 dB, FET half, otherwise as set. */
    [[nodiscard]] static float effectiveKneeDb(CompressorMode mode, float kneeDb) noexcept;

    /** The downward curve's output level for `inputDb`, with the mode's effective knee. */
    [[nodiscard]] static float downwardDb(const Settings& settings, float inputDb) noexcept;

    /** The upward boost in dB for `inputDb`: 0 at or above the upward threshold, capped at maxBoostDb and faded out toward silence. */
    [[nodiscard]] static float upwardBoostDb(const Settings& settings, float inputDb) noexcept;

    /** The total static gain in dB: (downwardDb - inputDb) + upwardBoostDb. */
    [[nodiscard]] static float gainDb(const Settings& settings, float inputDb) noexcept;

    /** One-pole coefficient exp(-1 / (seconds x sampleRate)). */
    [[nodiscard]] static float coefficient(double seconds, double sampleRate) noexcept;

    /** One smoothing step from `currentDb` toward `targetDb`: attack while the gain falls, release while it rises, timed by the mode. */
    [[nodiscard]] static float smooth(CompressorMode mode, float currentDb, float targetDb,
                                      float attackMs, float releaseMs, double sampleRate) noexcept;
};
