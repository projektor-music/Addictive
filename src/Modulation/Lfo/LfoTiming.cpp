/*
  ==============================================================================

    LfoTiming.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "LfoTiming.h"

#include "Core/Timing/TempoSource.h"

//==============================================================================

namespace
{
    // A dotted note is one and a half times its plain length, and a triplet two thirds of it. Two
    // named multipliers rather than the literals inline, because the dotted and triplet branches are
    // otherwise identical and a transposed pair would be silent.
    constexpr float dottedMultiplier  = 1.5f;
    constexpr float tripletMultiplier = 2.0f / 3.0f;

    constexpr float secondsPerMinute = 60.0f;
}

float LfoTiming::cycleQuarters(const LfoTimebase timebase, const int division) noexcept
{
    if (timebase == LfoTimebase::Hertz)
        return 0.0f;

    const auto quarters = divisionQuarters[(size_t) juce::jlimit(0, divisionCount - 1, division)];

    if (timebase == LfoTimebase::BeatDotted)
        return quarters * dottedMultiplier;

    if (timebase == LfoTimebase::BeatTriplet)
        return quarters * tripletMultiplier;

    return quarters;
}

float LfoTiming::cyclesPerSecond(const LfoTimebase timebase, const float rateHz, const int division,
                                 const double bpm) noexcept
{
    if (timebase == LfoTimebase::Hertz)
        return rateHz;

    // A stopped or absent tempo falls back rather than dividing by it, because a division over a
    // zero tempo is an infinite cycle rather than a slow one -- and the fallback is the same number
    // every other tempo consumer in the plugin lands on when the host reports none.
    const auto tempo = bpm > 0.0 ? (float) bpm : (float) TempoSource::fallbackBpm;

    // A tempo in BPM is already quarters per minute, so quarters per second is one division -- and a
    // cycle's rate is that over how many quarters the cycle spans.
    const auto quartersPerSecond = tempo / secondsPerMinute;

    return quartersPerSecond / cycleQuarters(timebase, division);
}
