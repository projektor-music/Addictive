/*
  ==============================================================================

    HarmonicInsert.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"

#include <array>

/** How many menu choices a block stores: type and slope lanes. */
inline constexpr int insertOptionCount = 2;

//==============================================================================
/**
    Which of the chain's three targets an effect is able to reach.

    Three named booleans rather than a bitmask: there are exactly three targets, they are not a set
    that grows, and every consumer asks about one of them by name. A mask would buy nothing but bit
    arithmetic at each of those call sites.

    A target an effect does not support is greyed and non-interactive on the slot face, which is why
    an effect TYPE states this rather than the face guessing it. Carried on InsertDescription, not on
    the insert itself -- the face has no instance to ask.
*/
struct InsertTargets
{
    bool volume = false;
    bool phase = false;
    bool ratio = false;
};

//==============================================================================
/**
    How much of an effect reaches each target, as 0..1 fractions.

    Normalised here where the parameter is a 0..100 percentage: the conversion happens once, at the
    engine's parameter boundary, exactly as the locked slot's degrees become a cycle fraction there.
    An effect therefore never has to know what unit a producer sees.
*/
struct InsertDepths
{
    float volume = 0.0f;
    float phase = 0.0f;
    float ratio = 0.0f;

    /** Whether the phase depth delays each harmonic's start instead of wrapping its phase. */
    bool phaseCycles = false;

    /**
        True when no target is being driven at all, which is what makes the effect skippable.

        A target whose face toggle is off arrives here as exactly 0, so switching every target off is
        indistinguishable from setting every depth to 0 -- which is the point of the toggles: the
        DEPTH VALUES survive the A/B where zeroing them would not.
    */
    [[nodiscard]] bool areAllZero() const noexcept
    {
        return volume == 0.0f && phase == 0.0f && ratio == 0.0f;
    }
};

//==============================================================================
/**
    One block's five generic parameter values, in declaration order, each already normalised to 0..1.

    Generic because the block does not know what occupies it. The effect type maps these onto whatever
    its own controls mean and says so through InsertDescription::parameters; nothing between the
    host and the effect interprets them.
*/
struct InsertParams
{
    std::array<float, ParameterConfigs::insertParamCount> values {};

    /** The block's menu choices, in lane order. */
    std::array<int, insertOptionCount> options {};
};

//==============================================================================
/** What one voice's insert needs to know; arrays run to `harmonicCount`, and a harmonic at 0 Hz is silent. */
struct VoiceResponseInput
{
    const std::array<double, Constants::harmonicAmount>& harmonicHz;
    int harmonicCount = 0;
    double sampleRate = 44100.0;

    /** The voice's pitch in MIDI notes. */
    double note = 60.0;
};

//==============================================================================
/** One insert's result for one voice. */
struct VoiceResponse
{
    /** Multiplied into each harmonic's volume; they arrive at 1. */
    std::array<float, Constants::harmonicAmount>& gains;

    /** Added to each harmonic's phase, in cycles; they arrive at 0. */
    std::array<float, Constants::harmonicAmount>& phases;

    /** Added to each harmonic's onset, in cycles, read at note start only; they arrive at 0. */
    std::array<float, Constants::harmonicAmount>& onsetCycles;
};

//==============================================================================
/**
    The three harmonic arrays an insert transforms, referenced in place rather than copied.

    References rather than pointers so an insert cannot be handed null, and in place rather than
    in-and-out so a chain of effects needs no intermediate buffers on the audio thread.

    The arrays hold the DRAWN values when the chain starts and the finished values when it ends. An
    insert sees whatever the effects before it left behind, which is the whole point of an ordered
    chain -- and the reason an effect must never assume the harmonic series it was designed against.
*/
struct CookedArrays
{
    std::array<float, Constants::harmonicAmount>& volumes;
    std::array<float, Constants::harmonicAmount>& phases;
    std::array<float, Constants::harmonicAmount>& ratios;

    /** How many of its own cycles each harmonic starts late; 0 everywhere unless a Phase Cycles remap ran. */
    std::array<float, Constants::harmonicAmount>& onsetCycles;
};

//==============================================================================
/**
    One insert block as the chain walk sees it: which effect is live in it, and what it is set to.

    `insert` is null for an empty block, which is how a chain with gaps in it stays a plain walk over
    five slots rather than a search for the occupied ones.
*/
struct InsertSlot
{
    const class HarmonicInsert* insert = nullptr;
    InsertDepths depths {};
    InsertParams params {};
};

//==============================================================================
/**
    The interface every harmonic effect implements: a transform over the three harmonic arrays.

    Deliberately narrow, and narrowed further once the UI was written: an insert TRANSFORMS, and
    everything else an effect is -- its name, which targets it can reach, whether it has an expanded
    editor, what its generic parameters mean -- is a property of the TYPE and lives in
    InsertDescription instead. That split is what makes the face possible at all, since the engine
    owns every instance privately and runs it on the audio thread.

    So an insert is handed the arrays, its depths and its parameter values, and transforms the arrays
    in place. It reads no parameter, resolves no handle, knows nothing about which block it sits in
    and nothing about how many effects run before or after it -- all of which are the chain walk's
    business, and none of which an effect can get wrong if it cannot see them.

    Threading & real-time: apply() runs on the AUDIO THREAD inside the engine's cook. It must not
    allocate, must not lock, must not look anything up by name and must not call anything that might.
    Instances are constructed on the message thread and outlive every call.

    Call order: apply() is called at most once per cook, in the position the chain's order list gives
    -- never in block order, and never at all when every depth is zero.

    Deliberately not handled here: neutrality at zero depth. The chain walk skips a block whose three
    depths are all zero, so an effect never has to implement its own no-op case and cannot get it
    wrong. An effect still decides what a PARTIAL depth means.
*/
class HarmonicInsert
{
public:
    /** Virtual, because the engine owns every insert through a base-class pointer. */
    virtual ~HarmonicInsert() = default;

    /**
        Transforms the harmonic arrays in place.

        @param arrays the three harmonic arrays as the effects before this one left them.
        @param depths how much of this effect reaches each target, each already 0..1.
        @param params this block's five generic parameter values, each already 0..1.
    */
    virtual void apply(CookedArrays& arrays, const InsertDepths& depths,
                       const InsertParams& params) const noexcept = 0;

    /** Whether this effect's response depends on the voice, which keeps it out of the shared cook's dirty check. */
    [[nodiscard]] virtual bool respondsPerVoice() const noexcept { return false; }

    /**
        Folds this effect's response for one voice into `response`; audio thread, allocates nothing.

        @param input    the voice's harmonics, as they stand at this block's position in the chain.
        @param depths   this voice's depths, each already 0..1.
        @param params   this voice's parameter values and this block's options.
        @param response the arrays to fold into.
    */
    virtual void applyToVoice(const VoiceResponseInput& input, const InsertDepths& depths, const InsertParams& params,
                              VoiceResponse& response) const noexcept
    {
        juce::ignoreUnused(input, depths, params, response);
    }

protected:
    /** Protected, because this class is only ever constructed as the base of a concrete effect. */
    HarmonicInsert() = default;
};
