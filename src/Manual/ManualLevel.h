/*
  ==============================================================================

    ManualLevel.h
    Created: 4 Oct 2026 10:13:07pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================

/** The three expertise levels; a level renders its own band and every band below it. */
enum class ManualLevel { Beginner = 0, Advanced = 1, Expert = 2 };

/** How many levels exist, and so how many bands an entry can hold. */
inline constexpr int manualLevelCount = 3;

/** "Beginner", "Advanced" or "Expert" -- also the band heading text a manual file uses. */
[[nodiscard]] inline juce::String manualLevelName(ManualLevel level)
{
    switch (level)
    {
        case ManualLevel::Beginner: return "Beginner";
        case ManualLevel::Advanced: return "Advanced";
        case ManualLevel::Expert:   return "Expert";
    }
    return "Beginner";
}

/** `index` clamped into 0..2 and cast, so a hand-edited settings file can never hold an invalid level. */
[[nodiscard]] inline ManualLevel manualLevelFromIndex(int index)
{
    return static_cast<ManualLevel>(juce::jlimit(0, manualLevelCount - 1, index));
}
