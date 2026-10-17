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
/** A Shimmer tonality: a space voicing plus its intervals. */
struct ShimmerVoicing
{
    ReverbVoicing base;
    float semitonesA;
    /** 0 for one shifter. */
    float semitonesB;
    /** The second shifter's share, 0 for one. */
    float mixB;
};

//==============================================================================
/** A Gated or Reverse tonality's tap envelope over u = 0..1 across the length. */
struct TapVoicing
{
    /** True: gain = u^exponent; false: rise, flat, fade. */
    bool reverse;
    /** Gated: linear rise from 0 to here. */
    float riseEnd;
    /** Gated: linear fade from here to 0 at u = 1. */
    float fadeStart;
    /** Reverse. */
    float exponent;
    float diffusionScale;
    /** The taps' low-pass corner. */
    float toneHz;
    /** Ghost's hollow, flipping taps. */
    bool alternateSign;
};

//==============================================================================
/** The reverb's mode shapes and tonality voicings, as constant tables. Pure and safe from any thread. */
class ReverbVoicings
{
public:
    /** Nothing to construct: this type is a named scope for constant tables, not an object. */
    ReverbVoicings() = delete;

    /** `mode`'s shape: Shimmer runs on Hall's lines, and Gated and Reverse on Plate's (unused) with no reflections. */
    [[nodiscard]] static const ReverbModeShape& shape(ReverbMode mode) noexcept;

    /** How many tonalities `mode` lists. */
    [[nodiscard]] static int tonalityCount(ReverbMode mode) noexcept;

    /** `mode`'s tonality `index`, clamped into its list; Shimmer answers its base voicing, Gated and Reverse Hall's first. */
    [[nodiscard]] static const ReverbVoicing& voicing(ReverbMode mode, int index) noexcept;

    /** Shimmer's tonality `index`, clamped. */
    [[nodiscard]] static const ShimmerVoicing& shimmerVoicing(int index) noexcept;

    /** Gated's or Reverse's tonality `index`, clamped; Gated's for any other mode. */
    [[nodiscard]] static const TapVoicing& tapVoicing(ReverbMode mode, int index) noexcept;

    /** Tap `tap`'s gain (before normalising, unsigned) for `voicing` among `count` taps, at u = tap / (count - 1). */
    [[nodiscard]] static float tapEnvelope(const TapVoicing& voicing, int tap, int count) noexcept;

    /** The longest line any mode and Size can ask for, plus modulation headroom: 0.5 s. */
    static constexpr double maxLineSeconds = 0.5;
};
