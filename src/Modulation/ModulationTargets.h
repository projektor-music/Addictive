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
#include "Core/Parameters/EffectConfigs.h"

#include <algorithm>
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

    //==============================================================================
    // The effect family: one block per type, one sub-block per instance, every number computed.

    /** Where the effect family starts. */
    static constexpr int effectTargetBase = 8192;

    /** The stride between two types: effectInstanceCap instances of effectInstanceStride numbers. */
    static constexpr int effectTypeStride = 1024;

    /** The stride between two instances of one type. */
    static constexpr int effectInstanceStride = 128;

    /** How many table rows an instance can address: offsets 0..79, the type's table in order. */
    static constexpr int effectParamCapacity = 80;

    /** The instance's bypass. */
    static constexpr int effectBypassOffset = 80;

    /** The first cable gain, plus nodeOrdinal * cablesPerNode + cable; inputs first, then outputs. */
    static constexpr int effectCableGainOffset = 88;

    /** The first output cable's mute, plus cable; the one output node. */
    static constexpr int effectCableMuteOffset = 112;

    /** The first output cable's solo, plus cable. */
    static constexpr int effectCableSoloOffset = 120;

    /** The first number `slot` owns. */
    [[nodiscard]] static constexpr int effectInstanceBase(const int slot) noexcept
    {
        return effectTargetBase + (int) EffectConfigs::typeOfSlot(slot) * effectTypeStride
               + EffectConfigs::setOfSlot(slot) * effectInstanceStride;
    }

    /** Row `index` of `slot`'s parameter table. */
    [[nodiscard]] static constexpr ModTarget effectParamTarget(const int slot, const int index) noexcept
    {
        return (ModTarget) (effectInstanceBase(slot) + index);
    }

    /** `slot`'s bypass. */
    [[nodiscard]] static constexpr ModTarget effectBypassTarget(const int slot) noexcept
    {
        return (ModTarget) (effectInstanceBase(slot) + effectBypassOffset);
    }

    /** One cable end's gain; `node` counts among the slot's inputs, or its outputs when `isOutput`. */
    [[nodiscard]] static constexpr ModTarget effectCableGainTarget(const int slot, const bool isOutput,
                                                                   const int node, const int cable) noexcept
    {
        const int ordinal = isOutput ? EffectConfigs::info(EffectConfigs::typeOfSlot(slot)).inputNodes + node : node;
        return (ModTarget) (effectInstanceBase(slot) + effectCableGainOffset + ordinal * EffectConfigs::cablesPerNode + cable);
    }

    /** Output cable slot `cable`'s mute. */
    [[nodiscard]] static constexpr ModTarget effectCableMuteTarget(const int slot, const int cable) noexcept
    {
        return (ModTarget) (effectInstanceBase(slot) + effectCableMuteOffset + cable);
    }

    /** Output cable slot `cable`'s solo. */
    [[nodiscard]] static constexpr ModTarget effectCableSoloTarget(const int slot, const int cable) noexcept
    {
        return (ModTarget) (effectInstanceBase(slot) + effectCableSoloOffset + cable);
    }

    /** The last number the effect family can produce: Filter's last instance's last solo. */
    static constexpr int largestEffectTargetNumber =
        effectTargetBase + ((int) EffectType::Filter + 1) * effectTypeStride - 1;

    static_assert(Constants::effectInstanceCap * effectInstanceStride <= effectTypeStride,
                  "a type's instances outgrow its block of target numbers");
    static_assert((EffectConfigs::maxInputNodes + EffectConfigs::maxOutputNodes) * EffectConfigs::cablesPerNode
                      <= effectCableMuteOffset - effectCableGainOffset,
                  "an instance's cable gains run into its mutes");
    static_assert(EffectConfigs::maxOutputNodes == 1,
                  "the mute and solo offsets assume one output node");

    /** The largest number this list can produce: the insert family's last or the effect family's last. */
    static constexpr int largestTargetNumber = std::max(
        (int) ModTarget::Osc1_InsertBase
            + (ParameterConfigs::insertBlockCount - 1) * insertTargetStride
            + insertParamTargetOffset + ParameterConfigs::insertParamCount - 1,
        largestEffectTargetNumber);

    /** Added to a target's number to name that target's Mod Matrix amount; above every real number, and frozen like them. */
    static constexpr int amountTargetOffset = 32768;

    // An amount number colliding with a real one would make a saved assignment drive the wrong value.
    static_assert(largestTargetNumber < amountTargetOffset, "the real targets have grown into the amount targets' numbers");

    /** The largest amount number: the largest real target's amount. */
    static constexpr int largestAmountTargetNumber = amountTargetOffset + largestTargetNumber;

    /** `target`'s amount target. */
    [[nodiscard]] static constexpr ModTarget amountTargetFor(const ModTarget target) noexcept
    {
        return (ModTarget) ((int) target + amountTargetOffset);
    }

    /** Where depth target numbers start; above every amount number, and frozen like them. */
    static constexpr int depthTargetOffset = 65536;

    /** Numbers per real target in the depth family: one per ModulationSourceId value. */
    static constexpr int depthSourceStride = 4;

    /** How many assignments one modulator may hold on one target. */
    static constexpr int maxAssignmentsPerPair = 4;

    /** Depth numbers per real target: one per (ModulationSourceId value, occurrence). */
    static constexpr int depthSlotsPerTarget = depthSourceStride * maxAssignmentsPerPair;

    // A modulator past the stride would make two pairs share a depth number.
    static_assert((int) ModulationSourceId::ModWheel < depthSourceStride, "a modulator has outgrown the depth stride");

    // Amounts past the offset would make an amount number read as a depth.
    static_assert(largestAmountTargetNumber < depthTargetOffset, "the amount targets have grown into the depth targets' numbers");

    /** The largest depth number: the largest real target's last source's last occurrence. */
    static constexpr int largestDepthTargetNumber =
        depthTargetOffset + largestTargetNumber * depthSlotsPerTarget + depthSlotsPerTarget - 1;

    /** The target that modulates the depth of `source`'s `occurrence`-th assignment on the real target `target`. */
    [[nodiscard]] static constexpr ModTarget depthTargetFor(const ModulationSourceId source, const ModTarget target,
                                                            const int occurrence = 0) noexcept
    {
        return (ModTarget) (depthTargetOffset + (int) target * depthSlotsPerTarget
                            + (int) source * maxAssignmentsPerPair + occurrence);
    }

    /** Whether `target` is a depth target. */
    [[nodiscard]] static constexpr bool isDepthTarget(const ModTarget target) noexcept
    {
        return (int) target >= depthTargetOffset;
    }

    /** The real target whose assignment a depth target scales. */
    [[nodiscard]] static constexpr ModTarget depthBaseTargetOf(const ModTarget target) noexcept
    {
        return (ModTarget) (((int) target - depthTargetOffset) / depthSlotsPerTarget);
    }

    /** The modulator whose assignment a depth target scales. */
    [[nodiscard]] static constexpr ModulationSourceId depthSourceOf(const ModTarget target) noexcept
    {
        return (ModulationSourceId) ((((int) target - depthTargetOffset) % depthSlotsPerTarget) / maxAssignmentsPerPair);
    }

    /** Which of its modulator's assignments on the base target a depth target scales, 0-based. */
    [[nodiscard]] static constexpr int depthOccurrenceOf(const ModTarget target) noexcept
    {
        return ((int) target - depthTargetOffset) % maxAssignmentsPerPair;
    }

    /** Whether `target` is an amount target rather than a real value or a depth. */
    [[nodiscard]] static constexpr bool isAmountTarget(const ModTarget target) noexcept
    {
        return (int) target >= amountTargetOffset && (int) target < depthTargetOffset;
    }

    /** The real target `target` scales, or `target` itself when it is real. */
    [[nodiscard]] static constexpr ModTarget baseTargetOf(const ModTarget target) noexcept
    {
        if (isDepthTarget(target))
            return depthBaseTargetOf(target);

        return isAmountTarget(target) ? (ModTarget) ((int) target - amountTargetOffset) : target;
    }

    // The assignment entry's declared range has to hold a target number, and it is authored in the
    // parameter tier, which cannot include this file. This is what stops the two drifting: widening
    // the target list past what an assignment can store fails the build here rather than silently
    // clamping a target number on load.
    static_assert((float) largestDepthTargetNumber <= DomainStateConfigs::modAssignmentLaneMax,
                  "a depth target number has outgrown the range the assignment entry declares");

    // Eight numbers per block, so a block's own eight must fit inside its stride. A stride raised
    // without the block contents growing is fine; the reverse is a silent collision with the next
    // block's depths.
    static_assert(insertParamTargetOffset + ParameterConfigs::insertParamCount <= insertTargetStride,
                  "an insert block declares more targets than its stride leaves room for");
};
