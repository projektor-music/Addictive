/*
  ==============================================================================

    AhdsrBinding.h
    Created: 31 Oct 2026 9:12:39am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>

#include "Modulation/ModulationTargets.h"

//==============================================================================

/** Which envelope an AhdsrComponent and its graph draw. */
struct AhdsrBinding
{
    static constexpr int parameterCount = 8;
    static constexpr int stageCount = 5;

    /** Attack, hold, decay, sustain, release, then the three tensions: the graph's own index order. */
    std::array<juce::String, parameterCount> parameterIds;

    /** The five stage targets, in column order. */
    std::array<ModTarget, stageCount> stageTargets;

    /** What the card is called to a screen reader and on its header. */
    juce::String title;

    /** The card's manual entry. */
    juce::String manualAnchor;

    /** The modulation source whose playhead the graph follows. */
    ModulationSourceId source = ModulationSourceId::AmpEnv;

    /** Whether sustain is stored in decibels rather than as a percentage. */
    bool sustainInDecibels = true;

    /** A sustain parameter value as a linear level, 0..1. */
    [[nodiscard]] float sustainToLevel(float value) const;

    /** A linear level as a sustain parameter value. */
    [[nodiscard]] float levelToSustain(float level) const;

    /** The anchor amplitude envelope. */
    [[nodiscard]] static AhdsrBinding ampEnvelope();

    /** Added envelope `instance`, 0-based. */
    [[nodiscard]] static AhdsrBinding envelope(int instance);
};
