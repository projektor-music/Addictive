/*
  ==============================================================================

    DelayTimeMapping.h
    Created: 17 Oct 2026 12:11:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"

#include <array>
#include <optional>

//==============================================================================
/** What a delay's 0..1 Time value means in each time mode. Pure; safe from any thread. */
class DelayTimeMapping
{
public:
    /** Nothing to construct: this type is a named scope for shared functions, not an object. */
    DelayTimeMapping() = delete;

    static constexpr float minMs = 0.1f, maxMs = 5000.0f, centreMs = 250.0f;
    static constexpr float minSamples = 1.0f, maxSamples = 4096.0f, centreSamples = 256.0f;
    static constexpr float minHz = 10.0f, maxHz = 5000.0f, centreHz = 220.0f;

    /** The longest delay any mode produces; the delay's buffer is sized from it. */
    static constexpr double maxSeconds = 8.0;

    /** One tempo division: its label and its length in quarter-note beats. */
    struct Division
    {
        const char* label;
        double beats;
    };

    static constexpr int divisionCount = 21;

    /** 1/64T, 1/64, 1/64D, 1/32T ... 1/2D, 1 Bar, 2 Bars, 4 Bars; a plain 1/N is 4/N beats, T is two thirds of it and D is half again. */
    [[nodiscard]] static const std::array<Division, divisionCount>& divisions();

    /** The division index `normalised` selects: round(normalised * (divisionCount - 1)). */
    [[nodiscard]] static int divisionIndex(float normalised) noexcept;

    /** The delay in seconds, clamped to 0..maxSeconds; `bpm` is read only in Synced, `sampleRate` only in Samples. */
    [[nodiscard]] static double seconds(DelayTimeMode mode, float normalised, double bpm, double sampleRate) noexcept;

    /** The Milliseconds-mode 0..1 value of `ms`, clamped to minMs..maxMs: the inverse of seconds() in that mode. */
    [[nodiscard]] static float normalisedForMs(float ms) noexcept;

    /** "250 ms", "1/8D", "256 smp", "220 Hz". */
    [[nodiscard]] static juce::String format(DelayTimeMode mode, float normalised);

    /** The 0..1 value `text` names in `mode`, or nullopt; a bare number reads in the mode's own unit, and Synced reads only a division label. */
    [[nodiscard]] static std::optional<float> parse(DelayTimeMode mode, const juce::String& text);
};
