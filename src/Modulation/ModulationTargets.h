/*
  ==============================================================================

    ModulationTargets.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"

//==============================================================================
/**
    Every value the modulation router can drive, and the number each one is stored as.

    **These numbers are frozen.** An assignment is serialized as its target's number, so reusing or
    renumbering one silently repoints saved patches at a different control. New targets append; a
    removed target's number is retired and never handed out again. Nothing derives a number from
    declaration order, parameter order or a hash, precisely so that none of those becomes load-bearing.

    The gaps are deliberate: each family owns a block with room to grow, so adding a pitch parameter
    does not push the insert numbers along.

    A target names a whole value, never one element of an array. The harmonic arrays are deliberately
    absent and will stay absent -- harmonic-domain modulation reaches them through the insert slots'
    own parameters, which act as the intermediary, because a target per partial would exhaust
    Constants::maxModulationAssignments almost immediately.

    A file-scope enum rather than a member of the scope class below, so every call site spells it
    `ModTarget::Osc1_Octave` -- the same arrangement ParameterScope uses, and for the same reason:
    the enum IS the scope, and nesting it inside another would say it twice.
*/
enum class ModTarget : int
{
    None = 0,

    // -- Oscillator 1, tuning (block 1) --
    Osc1_Octave           = 1,
    Osc1_Semitone         = 2,
    Osc1_Cent             = 3,
    Osc1_CoarsePitch      = 4,
    Osc1_FrequencyOffset  = 5,

    // -- Oscillator 1, harmonic basics (block 2) --
    Osc1_HarmonicPhase     = 16,
    Osc1_HarmonicRandomize = 17,
    Osc1_HarmonicCount     = 18,

    // -- Oscillator 1, output module (block 3) --
    // All four of the module's switches are targets, for the reason mute already is: gating the whole
    // oscillator rhythmically is the wanted effect.
    Osc1_OutputVolume   = 32,
    Osc1_OutputMute     = 33,
    Osc1_OutputPolarity = 34,
    Osc1_OutputHardClip = 35,
    Osc1_OutputSoftClip = 36,

    // -- The anchor amplitude envelope's own parameters (block 4) --
    AmpEnv_Attack         = 48,
    AmpEnv_Hold           = 49,
    AmpEnv_Decay          = 50,
    AmpEnv_Sustain        = 51,
    AmpEnv_Release        = 52,
    AmpEnv_AttackTension  = 53,
    AmpEnv_DecayTension   = 54,
    AmpEnv_ReleaseTension = 55,

    // -- LFO 1's own parameters (block 5) --
    Lfo1_Rate     = 64,
    Lfo1_Timebase = 65,

    // -- Oscillator 1's insert blocks (block 6), eight numbers per block --
    Osc1_InsertBase = 128
};

//==============================================================================
/**
    Which modulator an assignment comes from, stored the same way and frozen for the same reason.

    Slot-numbered from the start even though only two exist, because renumbering breaks saved patches.
*/
enum class ModulationSourceId : int
{
    None    = 0,
    AmpEnv  = 1,
    Lfo1    = 2,
    ModWheel = 3
};

//==============================================================================
/**
    The insert blocks' target numbering, which is the one family too large to author by hand.

    Five blocks of eight numbers each would be forty enumerators that differ only in an index, and a
    list like that is where a copy-paste error becomes a saved patch pointing at the wrong block. The
    four helpers below compute them instead, from one base and one stride, so a block's numbering
    cannot be got wrong in one place and right in another.

    A class with a deleted constructor rather than a namespace, per the project's rule for a scope
    holding shared functions and constants. The two enums above stay outside it because an enum is
    already its own scope.
*/
class ModulationTargets
{
public:
    /** Nothing to construct: this type is a named scope for shared declarations, not an object. */
    ModulationTargets() = delete;

    /**
        The stride between two insert blocks' target numbers.

        Sixteen for eight numbers in use -- three depths and five parameters -- so a block can double
        what it carries without any later block's numbers moving. Since the numbers are frozen, room
        left unused now is the only room there will ever be.
    */
    static constexpr int insertTargetStride = 16;

    /**
        Where one insert block's own five parameters start, relative to that block's base.

        Three, because the three target depths come first: volume, phase, then ratio, in the order the
        chain itself lists them.
    */
    static constexpr int insertParamTargetOffset = 3;

    /** Block `block`'s first target number, from which the eight it owns are counted. @param block 0-based. */
    [[nodiscard]] static constexpr int insertBlockBase(const int block) noexcept
    {
        return (int) ModTarget::Osc1_InsertBase + block * insertTargetStride;
    }

    /** Block `block`'s volume-target depth. @param block 0-based. */
    [[nodiscard]] static constexpr ModTarget insertDepthVolumeTarget(const int block) noexcept
    {
        return (ModTarget) insertBlockBase(block);
    }

    /** Block `block`'s phase-target depth. @param block 0-based. */
    [[nodiscard]] static constexpr ModTarget insertDepthPhaseTarget(const int block) noexcept
    {
        return (ModTarget) (insertBlockBase(block) + 1);
    }

    /** Block `block`'s ratio-target depth. @param block 0-based. */
    [[nodiscard]] static constexpr ModTarget insertDepthRatioTarget(const int block) noexcept
    {
        return (ModTarget) (insertBlockBase(block) + 2);
    }

    /**
        Block `block`'s generic parameter `index`.

        The parameter's MEANING is the occupying effect's, not this numbering's: an assignment stored
        onto block 3's second parameter stays on block 3's second parameter when a different effect
        moves in, exactly as the parameter itself does.

        @param block 0-based block index.
        @param index 0-based parameter index within that block.
    */
    [[nodiscard]] static constexpr ModTarget insertParamTarget(const int block, const int index) noexcept
    {
        return (ModTarget) (insertBlockBase(block) + insertParamTargetOffset + index);
    }

    /** The largest number this list can produce: the last block's last parameter. */
    static constexpr int largestTargetNumber =
        (int) ModTarget::Osc1_InsertBase
        + (ParameterConfigs::insertBlockCount - 1) * insertTargetStride
        + insertParamTargetOffset + ParameterConfigs::insertParamCount - 1;

    // The assignment entry's declared range has to hold a target number, and it is authored in the
    // parameter tier, which cannot include this file. This is what stops the two drifting: widening
    // the target list past what an assignment can store fails the build here rather than silently
    // clamping a target number on load.
    static_assert((float) largestTargetNumber <= DomainStateConfigs::modAssignmentLaneMax,
                  "a target number has outgrown the range the assignment entry declares");

    // Eight numbers per block, so a block's own eight must fit inside its stride. A stride raised
    // without the block contents growing is fine; the reverse is a silent collision with the next
    // block's depths.
    static_assert(insertParamTargetOffset + ParameterConfigs::insertParamCount <= insertTargetStride,
                  "an insert block declares more targets than its stride leaves room for");
};
