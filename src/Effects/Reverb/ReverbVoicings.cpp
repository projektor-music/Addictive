/*
  ==============================================================================

    ReverbVoicings.cpp
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ReverbVoicings.h"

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

    /** A mode fx-14 has not built yet falls back to Hall. */
    ReverbMode spaceModeOf(const ReverbMode mode) noexcept
    {
        return (int) mode >= 0 && (int) mode < (int) shapes.size() ? mode : ReverbMode::Hall;
    }

    template <size_t N>
    const ReverbVoicing& clampedFrom(const std::array<ReverbVoicing, N>& list, const int index) noexcept
    {
        return list[(size_t) juce::jlimit(0, (int) N - 1, index)];
    }
}

const ReverbModeShape& ReverbVoicings::shape(const ReverbMode mode) noexcept
{
    return shapes[(size_t) spaceModeOf(mode)];
}

int ReverbVoicings::tonalityCount(const ReverbMode mode) noexcept
{
    switch (spaceModeOf(mode))
    {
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
    switch (spaceModeOf(mode))
    {
        case ReverbMode::Room:      return clampedFrom(room, index);
        case ReverbMode::Chamber:   return clampedFrom(chamber, index);
        case ReverbMode::Plate:     return clampedFrom(plate, index);
        case ReverbMode::Cathedral: return clampedFrom(cathedral, index);
        case ReverbMode::Ambient:   return clampedFrom(ambient, index);
        case ReverbMode::Hall:
        default:                    return clampedFrom(hall, index);
    }
}
