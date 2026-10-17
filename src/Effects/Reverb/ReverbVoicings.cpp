/*
  ==============================================================================

    ReverbVoicings.cpp
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ReverbVoicings.h"

#include <cmath>

//==============================================================================

namespace
{
    /** The six space modes, in ReverbMode order from Room. */
    constexpr std::array<ReverbModeShape, 6> shapes {{
        { 40.0f,  12, { 11.3f, 13.7f, 17.1f, 19.9f }, { 23.3f, 29.1f, 31.7f, 37.9f },     1.0f, 0.5f },
        { 60.0f,  12, { 17.3f, 21.1f, 25.7f, 29.3f }, { 35.9f, 41.3f, 47.9f, 53.1f },     1.0f, 0.6f },
        { 90.0f,  12, { 29.3f, 35.1f, 41.9f, 47.3f }, { 59.7f, 71.3f, 83.9f, 97.1f },     0.9f, 0.8f },
        { 0.0f,   0,  { 7.9f, 9.7f, 11.3f, 13.1f },   { 15.7f, 18.9f, 21.7f, 24.1f },     1.3f, 0.7f },
        { 160.0f, 6,  { 41.3f, 53.9f, 61.7f, 73.1f }, { 97.3f, 113.9f, 131.7f, 151.3f },  0.8f, 0.7f },
        { 120.0f, 12, { 37.1f, 47.3f, 59.9f, 67.3f }, { 79.7f, 101.3f, 119.9f, 139.7f },  1.4f, 2.0f },
    }};

    // erTone, erTime, shortRatio, shortMix, damping, bass, mod, diffusion.
    constexpr std::array<ReverbVoicing, 6> room {{
        { 9000.0f,  0.9f, 0.40f, 0.35f, 1.0f, 0.9f, 0.5f, 1.0f },
        { 6000.0f,  1.0f, 0.50f, 0.30f, 1.3f, 1.1f, 0.4f, 0.9f },
        { 14000.0f, 0.8f, 0.60f, 0.20f, 0.5f, 0.9f, 0.3f, 0.7f },
        { 5000.0f,  1.1f, 0.35f, 0.45f, 1.5f, 1.0f, 0.5f, 1.0f },
        { 7000.0f,  0.5f, 0.25f, 0.60f, 1.6f, 0.8f, 0.3f, 0.8f },
        { 11000.0f, 1.3f, 0.70f, 0.15f, 0.7f, 1.2f, 0.4f, 0.8f },
    }};

    constexpr std::array<ReverbVoicing, 5> chamber {{
        { 10000.0f, 1.0f, 0.60f, 0.20f, 0.7f, 1.1f, 0.4f, 0.9f },
        { 12000.0f, 1.3f, 0.80f, 0.00f, 0.6f, 1.0f, 0.3f, 0.6f },
        { 5500.0f,  0.9f, 0.50f, 0.30f, 1.4f, 1.1f, 0.7f, 1.1f },
        { 6500.0f,  1.0f, 0.50f, 0.25f, 1.2f, 1.3f, 0.9f, 1.0f },
        { 15000.0f, 1.1f, 0.70f, 0.10f, 0.4f, 0.9f, 0.3f, 0.8f },
    }};

    constexpr std::array<ReverbVoicing, 6> hall {{
        { 8000.0f,  1.0f, 0.50f, 0.25f, 1.0f, 1.1f, 0.6f, 1.0f },
        { 7000.0f,  1.1f, 0.40f, 0.35f, 1.1f, 1.2f, 0.6f, 1.0f },
        { 5500.0f,  1.0f, 0.50f, 0.30f, 1.4f, 1.2f, 0.5f, 1.0f },
        { 12000.0f, 0.9f, 0.60f, 0.15f, 0.7f, 0.9f, 0.5f, 1.1f },
        { 9000.0f,  1.3f, 0.60f, 0.20f, 0.9f, 1.3f, 0.7f, 1.1f },
        { 10000.0f, 1.6f, 0.80f, 0.10f, 0.8f, 1.0f, 0.4f, 0.8f },
    }};

    /** Plate has no reflections, so its two ER columns are unused. */
    constexpr std::array<ReverbVoicing, 5> plate {{
        { 20000.0f, 1.0f, 0.60f, 0.15f, 0.4f, 0.8f, 0.6f, 1.1f },
        { 20000.0f, 1.0f, 0.50f, 0.25f, 0.8f, 1.0f, 0.8f, 1.1f },
        { 20000.0f, 1.0f, 0.60f, 0.10f, 0.3f, 0.8f, 0.5f, 1.2f },
        { 20000.0f, 1.0f, 0.50f, 0.25f, 1.6f, 1.1f, 0.6f, 1.1f },
        { 20000.0f, 1.0f, 0.40f, 0.35f, 1.2f, 1.2f, 1.0f, 1.0f },
    }};

    constexpr std::array<ReverbVoicing, 4> cathedral {{
        { 7000.0f, 1.0f, 0.50f, 0.20f, 1.0f, 1.3f, 0.5f, 0.9f },
        { 4500.0f, 0.8f, 0.40f, 0.30f, 1.6f, 1.4f, 0.4f, 0.8f },
        { 9000.0f, 1.2f, 0.60f, 0.15f, 0.8f, 1.2f, 0.6f, 1.0f },
        { 8000.0f, 0.7f, 0.40f, 0.30f, 1.0f, 1.0f, 0.5f, 1.0f },
    }};

    constexpr std::array<ReverbVoicing, 5> ambient {{
        { 8000.0f,  1.0f, 0.70f, 0.10f, 0.9f, 1.0f, 1.4f, 1.3f },
        { 5000.0f,  1.0f, 0.60f, 0.15f, 1.5f, 1.1f, 1.2f, 1.3f },
        { 6000.0f,  1.2f, 0.80f, 0.05f, 1.2f, 1.4f, 1.8f, 1.2f },
        { 3500.0f,  1.4f, 0.90f, 0.00f, 1.8f, 1.5f, 1.0f, 1.3f },
        { 14000.0f, 1.1f, 0.80f, 0.05f, 0.5f, 0.8f, 1.6f, 1.3f },
    }};

    /** Shimmer on Hall's lines with more diffusion and modulation; Gated and Reverse on Plate's lines with no reflections. */
    constexpr ReverbModeShape shimmerShape { 90.0f, 12, { 29.3f, 35.1f, 41.9f, 47.3f }, { 59.7f, 71.3f, 83.9f, 97.1f }, 1.3f, 1.2f };
    constexpr ReverbModeShape tapShape { 0.0f, 0, { 7.9f, 9.7f, 11.3f, 13.1f }, { 15.7f, 18.9f, 21.7f, 24.1f }, 1.3f, 0.7f };

    constexpr std::array<ShimmerVoicing, 4> shimmer {{
        { { 8000.0f,  1.0f, 0.6f, 0.10f, 0.8f, 1.0f, 1.2f, 1.2f }, 12.0f, 0.0f,  0.0f },
        { { 8000.0f,  1.0f, 0.6f, 0.10f, 0.8f, 1.0f, 1.2f, 1.2f }, 7.0f,  0.0f,  0.0f },
        { { 6000.0f,  1.1f, 0.7f, 0.05f, 1.0f, 1.1f, 1.5f, 1.3f }, 12.0f, 19.0f, 0.4f },
        { { 12000.0f, 1.0f, 0.7f, 0.05f, 0.5f, 0.8f, 1.0f, 1.3f }, 24.0f, 0.0f,  0.0f },
    }};

    // reverse, riseEnd, fadeStart, exponent, diffusion, toneHz, alternateSign.
    constexpr std::array<TapVoicing, 4> gated {{
        { false, 0.0f, 0.95f, 1.0f, 0.8f, 12000.0f, false },
        { false, 0.1f, 0.90f, 1.0f, 0.8f, 9000.0f,  false },
        { false, 0.0f, 0.70f, 1.0f, 1.0f, 7000.0f,  false },
        { false, 0.0f, 0.85f, 1.0f, 1.0f, 10000.0f, false },
    }};

    constexpr std::array<TapVoicing, 4> reverse {{
        { true, 0.0f, 1.0f, 1.0f, 1.0f, 10000.0f, false },
        { true, 0.0f, 1.0f, 3.0f, 0.8f, 9000.0f,  false },
        { true, 0.0f, 1.0f, 0.5f, 1.4f, 8000.0f,  true },
        { true, 0.0f, 1.0f, 2.0f, 1.0f, 14000.0f, false },
    }};

    /** A stored mode past the nine falls back to Hall. */
    ReverbMode knownModeOf(const ReverbMode mode) noexcept
    {
        return (int) mode >= 0 && (int) mode <= (int) ReverbMode::Reverse ? mode : ReverbMode::Hall;
    }

    template <size_t N>
    const ReverbVoicing& clampedFrom(const std::array<ReverbVoicing, N>& list, const int index) noexcept
    {
        return list[(size_t) juce::jlimit(0, (int) N - 1, index)];
    }
}

const ReverbModeShape& ReverbVoicings::shape(const ReverbMode mode) noexcept
{
    switch (knownModeOf(mode))
    {
        case ReverbMode::Shimmer: return shimmerShape;
        case ReverbMode::Gated:
        case ReverbMode::Reverse: return tapShape;
        default:                  return shapes[(size_t) knownModeOf(mode)];
    }
}

int ReverbVoicings::tonalityCount(const ReverbMode mode) noexcept
{
    switch (knownModeOf(mode))
    {
        case ReverbMode::Shimmer:   return (int) shimmer.size();
        case ReverbMode::Gated:     return (int) gated.size();
        case ReverbMode::Reverse:   return (int) reverse.size();
        case ReverbMode::Room:      return (int) room.size();
        case ReverbMode::Chamber:   return (int) chamber.size();
        case ReverbMode::Plate:     return (int) plate.size();
        case ReverbMode::Cathedral: return (int) cathedral.size();
        case ReverbMode::Ambient:   return (int) ambient.size();
        case ReverbMode::Hall:
        default:                    return (int) hall.size();
    }
}

const ReverbVoicing& ReverbVoicings::voicing(const ReverbMode mode, const int index) noexcept
{
    switch (knownModeOf(mode))
    {
        case ReverbMode::Shimmer:   return shimmerVoicing(index).base;
        case ReverbMode::Gated:
        case ReverbMode::Reverse:   return hall[0];
        case ReverbMode::Room:      return clampedFrom(room, index);
        case ReverbMode::Chamber:   return clampedFrom(chamber, index);
        case ReverbMode::Plate:     return clampedFrom(plate, index);
        case ReverbMode::Cathedral: return clampedFrom(cathedral, index);
        case ReverbMode::Ambient:   return clampedFrom(ambient, index);
        case ReverbMode::Hall:
        default:                    return clampedFrom(hall, index);
    }
}

const ShimmerVoicing& ReverbVoicings::shimmerVoicing(const int index) noexcept
{
    return shimmer[(size_t) juce::jlimit(0, (int) shimmer.size() - 1, index)];
}

const TapVoicing& ReverbVoicings::tapVoicing(const ReverbMode mode, const int index) noexcept
{
    const auto& list = mode == ReverbMode::Reverse ? reverse : gated;
    return list[(size_t) juce::jlimit(0, (int) list.size() - 1, index)];
}

float ReverbVoicings::tapEnvelope(const TapVoicing& voicing, const int tap, const int count) noexcept
{
    const float u = count > 1 ? juce::jlimit(0.0f, 1.0f, (float) tap / (float) (count - 1)) : 0.0f;

    if (voicing.reverse)
        return std::pow(u, voicing.exponent);

    const float rise = voicing.riseEnd > 0.0f ? juce::jmin(1.0f, u / voicing.riseEnd) : 1.0f;
    const float fade = u > voicing.fadeStart ? juce::jmax(0.0f, (1.0f - u) / juce::jmax(1.0e-6f, 1.0f - voicing.fadeStart)) : 1.0f;

    return rise * fade;
}
