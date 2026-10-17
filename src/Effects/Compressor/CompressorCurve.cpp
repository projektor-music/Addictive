/*
  ==============================================================================

    CompressorCurve.cpp
    Created: 17 Oct 2026 11:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "CompressorCurve.h"

#include <cmath>

//==============================================================================

namespace
{
    constexpr float glueMinimumKneeDb = 6.0f;

    /** Glue reaches its longest release, three times the set one, at this much reduction. */
    constexpr float glueFullReleaseDb = 12.0f;

    /** Opto releases fast while more than this far down, slow after. */
    constexpr float optoFastReleaseDb = -3.0f;
}

float CompressorCurve::effectiveKneeDb(const CompressorMode mode, const float kneeDb) noexcept
{
    switch (mode)
    {
        case CompressorMode::Glue: return juce::jmax(glueMinimumKneeDb, kneeDb);
        case CompressorMode::Fet:  return kneeDb * 0.5f;
        default:                   return kneeDb;
    }
}

float CompressorCurve::downwardDb(const Settings& settings, const float inputDb) noexcept
{
    const float threshold = settings.thresholdDb;
    const float ratio = juce::jmax(1.0f, settings.ratio);
    const float knee = juce::jmax(0.0f, effectiveKneeDb(settings.mode, settings.kneeDb));
    const float over = inputDb - threshold;

    if (2.0f * over < -knee)
        return inputDb;

    if (knee > 0.0f && 2.0f * std::abs(over) <= knee)
    {
        const float into = over + knee * 0.5f;
        return inputDb + (1.0f / ratio - 1.0f) * into * into / (2.0f * knee);
    }

    return threshold + over / ratio;
}

float CompressorCurve::upwardBoostDb(const Settings& settings, const float inputDb) noexcept
{
    const float threshold = settings.upThresholdDb;
    const float ratio = juce::jmax(1.0f, settings.upRatio);

    if (inputDb >= threshold)
        return 0.0f;

    const float boost = juce::jmin(maxBoostDb, (threshold + (inputDb - threshold) / ratio) - inputDb);
    const float fade = juce::jlimit(0.0f, 1.0f, (inputDb - boostFadeBottomDb) / (boostFadeTopDb - boostFadeBottomDb));

    return boost * fade;
}

float CompressorCurve::gainDb(const Settings& settings, const float inputDb) noexcept
{
    return (downwardDb(settings, inputDb) - inputDb) + upwardBoostDb(settings, inputDb);
}

float CompressorCurve::coefficient(const double seconds, const double sampleRate) noexcept
{
    return (float) std::exp(-1.0 / juce::jmax(1.0e-6, seconds * sampleRate));
}

float CompressorCurve::smooth(const CompressorMode mode, const float currentDb, const float targetDb, float attackMs,
                              float releaseMs, const double sampleRate) noexcept
{
    switch (mode)
    {
        case CompressorMode::Fet:
            attackMs *= 0.25f;
            releaseMs *= 0.5f;
            break;

        case CompressorMode::Opto:
            attackMs *= 2.0f;
            releaseMs *= currentDb < optoFastReleaseDb ? 0.3f : 3.0f;
            break;

        case CompressorMode::Glue:
            releaseMs *= 1.0f + 2.0f * juce::jlimit(0.0f, 1.0f, -currentDb / glueFullReleaseDb);
            break;

        case CompressorMode::Clean:
        default:
            break;
    }

    const float timeMs = targetDb < currentDb ? attackMs : releaseMs;
    const float a = coefficient((double) timeMs / 1000.0, sampleRate);

    return targetDb + a * (currentDb - targetDb);
}
