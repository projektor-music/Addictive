/*
  ==============================================================================

    DelayTimeMapping.cpp
    Created: 17 Oct 2026 12:11:00am
    Author:  Projektor

  ==============================================================================
*/

#include "DelayTimeMapping.h"

#include "Core/Parameters/ParameterFormats.h"
#include "Core/Timing/TempoSource.h"

#include <cmath>

//==============================================================================

namespace
{
    /** A skewed range from `min` to `max` whose half travel lands on `centre`. */
    juce::NormalisableRange<float> skewedRange(const float min, const float max, const float centre)
    {
        juce::NormalisableRange<float> range(min, max);
        range.setSkewForCentre(centre);
        return range;
    }

    /** One mode's range; Synced, which has none, answers the milliseconds one and is never asked. */
    const juce::NormalisableRange<float>& rangeFor(const DelayTimeMode mode)
    {
        static const auto milliseconds = skewedRange(DelayTimeMapping::minMs, DelayTimeMapping::maxMs, DelayTimeMapping::centreMs);
        static const auto samples = skewedRange(DelayTimeMapping::minSamples, DelayTimeMapping::maxSamples, DelayTimeMapping::centreSamples);
        static const auto frequency = skewedRange(DelayTimeMapping::minHz, DelayTimeMapping::maxHz, DelayTimeMapping::centreHz);

        switch (mode)
        {
            case DelayTimeMode::Samples:   return samples;
            case DelayTimeMode::Frequency: return frequency;
            default:                       return milliseconds;
        }
    }

    /** `normalised` in `mode`'s own unit: milliseconds, whole samples or hertz. */
    float plainValue(const DelayTimeMode mode, const float normalised)
    {
        const float plain = rangeFor(mode).convertFrom0to1(juce::jlimit(0.0f, 1.0f, normalised));
        return mode == DelayTimeMode::Samples ? std::round(plain) : plain;
    }
}

const std::array<DelayTimeMapping::Division, DelayTimeMapping::divisionCount>& DelayTimeMapping::divisions()
{
    static constexpr std::array<Division, divisionCount> table {{
        { "1/64T", 4.0 / 64.0 * 2.0 / 3.0 }, { "1/64", 4.0 / 64.0 }, { "1/64D", 4.0 / 64.0 * 1.5 },
        { "1/32T", 4.0 / 32.0 * 2.0 / 3.0 }, { "1/32", 4.0 / 32.0 }, { "1/32D", 4.0 / 32.0 * 1.5 },
        { "1/16T", 4.0 / 16.0 * 2.0 / 3.0 }, { "1/16", 4.0 / 16.0 }, { "1/16D", 4.0 / 16.0 * 1.5 },
        { "1/8T",  4.0 / 8.0 * 2.0 / 3.0 },  { "1/8",  4.0 / 8.0 },  { "1/8D",  4.0 / 8.0 * 1.5 },
        { "1/4T",  4.0 / 4.0 * 2.0 / 3.0 },  { "1/4",  4.0 / 4.0 },  { "1/4D",  4.0 / 4.0 * 1.5 },
        { "1/2T",  4.0 / 2.0 * 2.0 / 3.0 },  { "1/2",  4.0 / 2.0 },  { "1/2D",  4.0 / 2.0 * 1.5 },
        { "1 Bar", 4.0 }, { "2 Bars", 8.0 }, { "4 Bars", 16.0 }
    }};

    return table;
}

float DelayTimeMapping::normalisedForMs(const float ms) noexcept
{
    return rangeFor(DelayTimeMode::Milliseconds).convertTo0to1(juce::jlimit(minMs, maxMs, ms));
}

int DelayTimeMapping::divisionIndex(const float normalised) noexcept
{
    return juce::jlimit(0, divisionCount - 1, juce::roundToInt(juce::jlimit(0.0f, 1.0f, normalised) * (float) (divisionCount - 1)));
}

double DelayTimeMapping::seconds(const DelayTimeMode mode, const float normalised, const double bpm, const double sampleRate) noexcept
{
    double result = 0.0;

    switch (mode)
    {
        case DelayTimeMode::Milliseconds:
            result = plainValue(mode, normalised) / 1000.0;
            break;

        case DelayTimeMode::Synced:
            result = bpm > 0.0 ? divisions()[(size_t) divisionIndex(normalised)].beats * 60.0 / bpm : 0.0;
            break;

        case DelayTimeMode::Samples:
            result = sampleRate > 0.0 ? plainValue(mode, normalised) / sampleRate : 0.0;
            break;

        case DelayTimeMode::Frequency:
            result = 1.0 / plainValue(mode, normalised);
            break;
    }

    return juce::jlimit(0.0, maxSeconds, result);
}

juce::String DelayTimeMapping::format(const DelayTimeMode mode, const float normalised)
{
    switch (mode)
    {
        case DelayTimeMode::Synced:
            return divisions()[(size_t) divisionIndex(normalised)].label;

        case DelayTimeMode::Samples:
            return juce::String(juce::roundToInt(plainValue(mode, normalised))) + " smp";

        case DelayTimeMode::Frequency:
            return ParameterFormats::format(ParameterFormats::Unit::Hertz, plainValue(mode, normalised),
                                            ParameterFormats::adaptiveDecimals) + " Hz";

        case DelayTimeMode::Milliseconds:
        default:
            return ParameterFormats::format(ParameterFormats::Unit::Milliseconds, plainValue(mode, normalised),
                                            ParameterFormats::adaptiveDecimals) + " ms";
    }
}

std::optional<float> DelayTimeMapping::parse(const DelayTimeMode mode, const juce::String& text)
{
    if (mode == DelayTimeMode::Synced)
    {
        const auto trimmed = text.trim();

        for (int index = 0; index < divisionCount; ++index)
            if (trimmed.equalsIgnoreCase(divisions()[(size_t) index].label))
                return (float) index / (float) (divisionCount - 1);

        return std::nullopt;
    }

    // Each mode parses as the unit its number is in; samples are a bare count, so Normalised.
    const auto unit = mode == DelayTimeMode::Milliseconds ? ParameterFormats::Unit::Milliseconds
                    : mode == DelayTimeMode::Frequency    ? ParameterFormats::Unit::Hertz
                                                          : ParameterFormats::Unit::Normalised;

    const auto parsed = ParameterFormats::parse(unit, text, TempoSource::fallbackBpm);

    if (! parsed.has_value())
        return std::nullopt;

    const auto& range = rangeFor(mode);
    return range.convertTo0to1(juce::jlimit(range.start, range.end, (float) *parsed));
}
