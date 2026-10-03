/*
  ==============================================================================

    LfoTiming.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"

#include <array>

//==============================================================================
/**
    What a rate is counted in.

    Orthogonal to LfoTrigger, and deliberately named so the two cannot be confused: this decides how
    long a cycle is, while LfoTrigger decides where its phase starts. Stored as a number, so the
    order is frozen and new entries append -- Keytrack and Note Length are the expected next two.
*/
enum class LfoTimebase : int
{
    Hertz       = 0,    // The rate parameter, read directly in Hz
    Beat        = 1,    // The selected division, straight
    BeatDotted  = 2,    // The selected division, one and a half times as long
    BeatTriplet = 3     // The selected division, two thirds as long
};

/**
    Where a cycle's phase starts.

    Stored as a number, so the order is frozen.
*/
enum class LfoTrigger : int
{
    Note      = 0,      // Each voice owns its phase, restarted at that voice's note-on
    Free      = 1,      // One shared phase running from the render's start, read by every voice
    Transport = 2,      // Phase derived from the host's bar position, so the cycle is locked to the timeline
    Envelope  = 3       // Each voice plays one cycle from its note-on, then holds the curve's end
};

//==============================================================================
/**
    The one scope the LFO's timing vocabulary lives in: the frozen tables and the rate conversion.

    A class with a deleted constructor rather than a namespace, per the project's rule for a scope
    holding shared functions and constants. The two enums above stay outside it because an enum is
    already its own scope -- the same arrangement ModulationTargets uses.
*/
class LfoTiming
{
public:
    /** Nothing to construct: this type is a named scope for shared declarations, not an object. */
    LfoTiming() = delete;

    /**
        The beat divisions a synced rate may take, longest first, as their length in quarter notes.

        A frozen table rather than a computed series, because the stored value is an index into it:
        adding a division in the middle would repoint every saved patch. Appending is safe.
    */
    static constexpr std::array<float, 7> divisionQuarters { 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f };

    /** The label each division shows, in the same order. */
    static constexpr std::array<const char*, 7> divisionNames { "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/16" };

    /** How many divisions the table holds, which is the ceiling the division entry declares. */
    static constexpr int divisionCount = (int) divisionQuarters.size();

    /** The highest number LfoTimebase stores, which is the ceiling its entry declares. */
    static constexpr int timebaseMax = (int) LfoTimebase::BeatTriplet;

    /** The highest number LfoTrigger stores, which is the ceiling its entry declares. */
    static constexpr int triggerMax = (int) LfoTrigger::Envelope;

    // The three entries backing these enums declare their own ceilings in the parameter tier, which
    // cannot include this file. This is what stops the two drifting: appending a division or an enum
    // value without widening its entry fails the build here rather than silently clamping a stored
    // number on load.
    static_assert((float) (divisionCount - 1) == DomainStateConfigs::lfo1DivisionMax,
                  "the division table has outgrown the range its entry declares");
    static_assert((float) timebaseMax == DomainStateConfigs::lfo1TimebaseMax,
                  "LfoTimebase has outgrown the range its entry declares");
    static_assert((float) triggerMax == DomainStateConfigs::lfo1TriggerMax,
                  "LfoTrigger has outgrown the range its entry declares");

    /**
        How many cycles pass per second, given the timebase, the rate and the tempo.

        The one place the four timebases differ, so a dotted rate cannot end up computed two ways.
        Returns a positive value for every input: a zero or negative tempo falls back to
        TempoSource::fallbackBpm, since a division divided by a stopped tempo is not a rate.

        @param timebase which of the four counts the rate.
        @param rateHz   the rate parameter, used only by Hertz.
        @param division an index into divisionQuarters, clamped.
        @param bpm      the host's tempo.
    */
    [[nodiscard]] static float cyclesPerSecond(LfoTimebase timebase, float rateHz, int division,
                                               double bpm) noexcept;

    /**
        How long one cycle is in quarter notes, for the timebases counted in beats.

        Separate from cyclesPerSecond() because the transport path needs the length in QUARTERS
        rather than in seconds: a phase locked to the timeline is a bar position divided by this,
        and routing it through a tempo and back would be the same number computed twice.

        Answers zero for Hertz, which has no length in quarters at all -- the caller that asks is
        the one branch that has already excluded it.

        @param timebase which of the four counts the rate.
        @param division an index into divisionQuarters, clamped.
    */
    [[nodiscard]] static float cycleQuarters(LfoTimebase timebase, int division) noexcept;
};
