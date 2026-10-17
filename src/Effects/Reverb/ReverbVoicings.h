/*
  ==============================================================================

    ReverbVoicings.h
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"

#include <array>

//==============================================================================
/** One mode's fixed shape. */
struct ReverbModeShape
{
    /** The reflection pattern's length at ER Size 50 %; 0 for none. */
    float erSpanMs;
    /** 12, 6, or 0. */
    int erTaps;
    /** The short group's lengths at Size 50 %. */
    std::array<float, 4> shortLinesMs;
    /** The long group's lengths at Size 50 %. */
    std::array<float, 4> longLinesMs;
    float diffusionScale;
    float modScale;
};

//==============================================================================
/** One tonality's internal colour; no field is a visible parameter. */
struct ReverbVoicing
{
    /** The reflections' low-pass corner. */
    float erToneHz;
    /** Multiplies every reflection time. */
    float erTimeScale;
    /** The short group's decay as a fraction of Decay. */
    float shortRatio;
    /** 0 sustained .. 1 all short. */
    float shortMix;
    /** Multiplies Damping. */
    float dampingScale;
    /** Multiplies Bass Decay. */
    float bassScale;
    /** Multiplies Mod Depth. */
    float modScale;
    /** Multiplies Diffusion. */
    float diffusionScale;
};

//==============================================================================
/** The reverb's mode shapes and tonality voicings, as constant tables. Pure and safe from any thread. */
class ReverbVoicings
{
public:
    /** Nothing to construct: this type is a named scope for constant tables, not an object. */
    ReverbVoicings() = delete;

    /** `mode`'s shape; Hall's for a mode without one yet. */
    [[nodiscard]] static const ReverbModeShape& shape(ReverbMode mode) noexcept;

    /** How many tonalities `mode` lists. */
    [[nodiscard]] static int tonalityCount(ReverbMode mode) noexcept;

    /** `mode`'s tonality `index`, clamped into its list. */
    [[nodiscard]] static const ReverbVoicing& voicing(ReverbMode mode, int index) noexcept;

    /** The longest line any mode and Size can ask for, plus modulation headroom: 0.5 s. */
    static constexpr double maxLineSeconds = 0.5;
};
