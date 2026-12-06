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
    Osc1_OutputAmpEnv   = 37,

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

    Numbered by hand rather than by type and instance, because renumbering breaks saved patches: the
    first three predate the instance pools, so LFO 1 stays at 2 and LFO 2 onward follow the wheel.
*/
enum class ModulationSourceId : int
{
    None = 0, AmpEnv = 1, Lfo1 = 2, ModWheel = 3,
    Lfo2 = 4, Lfo3 = 5, Lfo4 = 6, Lfo5 = 7, Lfo6 = 8, Lfo7 = 9, Lfo8 = 10,
    Env1 = 11, Env2 = 12, Env3 = 13, Env4 = 14, Env5 = 15, Env6 = 16, Env7 = 17, Env8 = 18,
    ModWheel2 = 19, ModWheel3 = 20, ModWheel4 = 21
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
    // The envelope modulators, computed like the insert blocks.

    /** One past the highest declared ModulationSourceId. */
    static constexpr int sourceIdCount = (int) ModulationSourceId::ModWheel4 + 1;

    /** Where the envelope modulators' numbers start. */
    static constexpr int envelopeTargetBase = 2048;

    /** The stride between two envelopes: eight numbers in use, doubled for room. */
    static constexpr int envelopeTargetStride = 16;

    enum EnvelopeTargetOffset { envAttackOffset = 0, envHoldOffset, envDecayOffset, envSustainOffset, envReleaseOffset,
                                envAttackTensionOffset, envDecayTensionOffset, envReleaseTensionOffset, envOffsetCount };

    /** Envelope `instance`'s value at `offset`. @param instance 0-based. */
    [[nodiscard]] static constexpr ModTarget envelopeTarget(const int instance, const int offset) noexcept
    {
        return (ModTarget) (envelopeTargetBase + instance * envelopeTargetStride + offset);
    }

    /** Envelope `instance`'s source id. @param instance 0-based. */
    [[nodiscard]] static constexpr ModulationSourceId envelopeSource(const int instance) noexcept
    {
        return (ModulationSourceId) ((int) ModulationSourceId::Env1 + instance);
    }

    /** Where LFO 2 onward's numbers start; LFO 1 keeps its frozen block-5 pair. */
    static constexpr int lfoTargetBase = 4096;

    /** The stride between two LFOs. */
    static constexpr int lfoTargetStride = 16;

    enum LfoTargetOffset { lfoRateOffset = 0, lfoTimebaseOffset };

    /** LFO `instance`'s value at `offset`: Lfo1_Rate + offset for instance 0, computed above that. */
    [[nodiscard]] static constexpr ModTarget lfoTarget(const int instance, const int offset) noexcept
    {
        return instance == 0 ? (ModTarget) ((int) ModTarget::Lfo1_Rate + offset)
                             : (ModTarget) (lfoTargetBase + (instance - 1) * lfoTargetStride + offset);
    }

    /** LFO `instance`'s source id. @param instance 0-based. */
    [[nodiscard]] static constexpr ModulationSourceId lfoSource(const int instance) noexcept
    {
        return instance == 0 ? ModulationSourceId::Lfo1 : (ModulationSourceId) (3 + instance);
    }

    /** `source`'s 0-based envelope instance, or -1 for any other modulator. */
    [[nodiscard]] static constexpr int envelopeInstanceOf(const ModulationSourceId source) noexcept
    {
        return source >= ModulationSourceId::Env1 && source <= ModulationSourceId::Env8
                   ? (int) source - (int) ModulationSourceId::Env1
                   : -1;
    }

    /** `source`'s 0-based LFO instance, or -1 for any other modulator. */
    [[nodiscard]] static constexpr int lfoInstanceOf(const ModulationSourceId source) noexcept
    {
        if (source == ModulationSourceId::Lfo1)
            return 0;

        return source >= ModulationSourceId::Lfo2 && source <= ModulationSourceId::Lfo8 ? (int) source - 3 : -1;
    }

    /** Mod Wheel `instance`'s source, 0-based; the first keeps the id saved patches hold. */
    [[nodiscard]] static constexpr ModulationSourceId modWheelSource(const int instance) noexcept
    {
        return instance == 0 ? ModulationSourceId::ModWheel : (ModulationSourceId) (18 + instance);
    }

    /** `source`'s 0-based Mod Wheel instance, or -1 for any other modulator. */
    [[nodiscard]] static constexpr int modWheelInstanceOf(const ModulationSourceId source) noexcept
    {
        if (source == ModulationSourceId::ModWheel)
            return 0;

        return source >= ModulationSourceId::ModWheel2 && source <= ModulationSourceId::ModWheel4 ? (int) source - 18 : -1;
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

    //==============================================================================
    // The generator family: generator 1 keeps its frozen numbers, and every number above it is that
    // number moved up by whole strides.

    /** Where generators 2 to 8 start: above every effect number, and below the mixer family. */
    static constexpr int generatorTargetBase = 24576;

    /** The stride between generators; generator 1's numbers end below it. */
    static constexpr int generatorTargetStride = 256;

    /** Generator 1's last number: its last block's last parameter. */
    static constexpr int largestFirstGeneratorTargetNumber =
        (int) ModTarget::Osc1_InsertBase + (ParameterConfigs::insertBlockCount - 1) * insertTargetStride
        + insertParamTargetOffset + ParameterConfigs::insertParamCount - 1;

    /** `target`, which is generator 1's, for `generator`, 0-based; generator 0 returns it unchanged. */
    [[nodiscard]] static constexpr ModTarget generatorTarget(const int generator, const ModTarget target) noexcept
    {
        return generator == 0 ? target
                              : (ModTarget) (generatorTargetBase + (generator - 1) * generatorTargetStride + (int) target);
    }

    /** The 0-based generator owning `target`, or -1 for a value no generator owns. */
    [[nodiscard]] static constexpr int generatorOf(const ModTarget target) noexcept
    {
        const int number = (int) target;

        if (number >= generatorTargetBase
            && number < generatorTargetBase + (Constants::generatorSlotCount - 1) * generatorTargetStride)
            return (number - generatorTargetBase) / generatorTargetStride + 1;

        const bool isFirst = (number > (int) ModTarget::None && number < (int) ModTarget::AmpEnv_Attack)
                             || (number >= (int) ModTarget::Osc1_InsertBase && number <= largestFirstGeneratorTargetNumber);

        return isFirst ? 0 : -1;
    }

    /** Generator 1's number for `target`, which any generator may own. */
    [[nodiscard]] static constexpr ModTarget firstGeneratorTargetOf(const ModTarget target) noexcept
    {
        return (int) target >= generatorTargetBase ? (ModTarget) (((int) target - generatorTargetBase) % generatorTargetStride)
                                                   : target;
    }

    // An effect past the generator base would make its numbers read as a generator's.
    static_assert(largestEffectTargetNumber < generatorTargetBase, "the effects have grown into the generator family's numbers");

    // A number past the stride would land on the next generator's.
    static_assert(largestFirstGeneratorTargetNumber < generatorTargetStride, "generator 1's numbers have outgrown the stride");

    //==============================================================================
    // The mixer family: the matrix's two halves, then each channel's controls.

    /** Where the mixer family starts: above every generator number. */
    static constexpr int mixerTargetBase = 26624;

    enum MixerChannelOffset { mixerVolumeOffset = 0, mixerPanOffset, mixerWidthOffset, mixerMuteOffset, mixerSoloOffset };

    /** Slot `source`'s modulation amount onto slot `destination`. */
    [[nodiscard]] static constexpr ModTarget modAmountTarget(const int source, const int destination) noexcept
    {
        return (ModTarget) (mixerTargetBase + 8 * source + destination);
    }

    /** Slot `slot`'s level into mixer channel `channel`. */
    [[nodiscard]] static constexpr ModTarget sendLevelTarget(const int slot, const int channel) noexcept
    {
        return (ModTarget) (mixerTargetBase + 64 + 8 * slot + channel);
    }

    /** Mixer channel `channel`'s control at `offset`. */
    [[nodiscard]] static constexpr ModTarget channelTarget(const int channel, const int offset) noexcept
    {
        return (ModTarget) (mixerTargetBase + 128 + 8 * channel + offset);
    }

    /** The largest number this list can produce: channel 8's solo. */
    static constexpr int largestTargetNumber = mixerTargetBase + 128 + 8 * (Constants::outputBusCount - 1) + mixerSoloOffset;

    // A generator past the base would make its numbers read as the mixer's.
    static_assert(generatorTargetBase + (Constants::generatorSlotCount - 1) * generatorTargetStride <= mixerTargetBase,
                  "the generators have grown into the mixer family's numbers");

    // Past this the classic depth numbers would run into the extended family's.
    static_assert(largestTargetNumber < 28672, "the mixer family has outgrown the classic depth family");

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

    /** Numbers per real target in the classic depth family: one per ModulationSourceId value below this. */
    static constexpr int depthSourceStride = 4;

    /** How many assignments one modulator may hold on one target. */
    static constexpr int maxAssignmentsPerPair = 4;

    /** Classic depth numbers per real target: one per (ModulationSourceId value, occurrence). */
    static constexpr int depthSlotsPerTarget = depthSourceStride * maxAssignmentsPerPair;

    /** The depth slots the router allocates per real target. */
    static constexpr int routerDepthSlotsPerTarget = sourceIdCount * maxAssignmentsPerPair;

    /** Where depth numbers for source ids at or above depthSourceStride start, keeping every earlier number frozen. */
    static constexpr int extendedDepthOffset = 524288;

    /** Depth numbers per real target in the extended family: source ids 4..31, four occurrences each. */
    static constexpr int extendedDepthSlotsPerTarget = 112;

    // The first modulators must keep the numbers saved patches hold.
    static_assert((int) ModulationSourceId::ModWheel < depthSourceStride, "a modulator has outgrown the depth stride");

    // A source past the extended family would make two pairs share a depth number.
    static_assert((sourceIdCount - depthSourceStride) * maxAssignmentsPerPair <= extendedDepthSlotsPerTarget,
                  "a modulator has outgrown the extended depth family");

    // Amounts past the offset would make an amount number read as a depth.
    static_assert(largestAmountTargetNumber < depthTargetOffset, "the amount targets have grown into the depth targets' numbers");

    // The classic family past the offset would make one of its numbers read as an extended one.
    static_assert(depthTargetOffset + largestTargetNumber * depthSlotsPerTarget + depthSlotsPerTarget - 1 < extendedDepthOffset,
                  "the classic depth numbers have grown into the extended family");

    // An envelope past the LFO base would make its numbers read as an LFO's.
    static_assert(envelopeTargetBase + Constants::modulatorInstanceCap * envelopeTargetStride - 1 < lfoTargetBase,
                  "the envelopes have grown into the LFO targets' numbers");

    // An LFO past the effect base would make its numbers read as an effect's.
    static_assert(lfoTargetBase + (Constants::modulatorInstanceCap - 1) * lfoTargetStride - 1 < effectTargetBase,
                  "the LFOs have grown into the effect targets' numbers");

    /** The largest depth number: the largest real target's last extended source's last occurrence. */
    static constexpr int largestDepthTargetNumber =
        extendedDepthOffset + largestTargetNumber * extendedDepthSlotsPerTarget + extendedDepthSlotsPerTarget - 1;

    /** The target that modulates the depth of `source`'s `occurrence`-th assignment on the real target `target`. */
    [[nodiscard]] static constexpr ModTarget depthTargetFor(const ModulationSourceId source, const ModTarget target,
                                                            const int occurrence = 0) noexcept
    {
        if ((int) source < depthSourceStride)
            return (ModTarget) (depthTargetOffset + (int) target * depthSlotsPerTarget
                                + (int) source * maxAssignmentsPerPair + occurrence);

        return (ModTarget) (extendedDepthOffset + (int) target * extendedDepthSlotsPerTarget
                            + ((int) source - depthSourceStride) * maxAssignmentsPerPair + occurrence);
    }

    /** Whether `target` is a depth target. */
    [[nodiscard]] static constexpr bool isDepthTarget(const ModTarget target) noexcept
    {
        return (int) target >= depthTargetOffset;
    }

    /** The real target whose assignment a depth target scales. */
    [[nodiscard]] static constexpr ModTarget depthBaseTargetOf(const ModTarget target) noexcept
    {
        if ((int) target >= extendedDepthOffset)
            return (ModTarget) (((int) target - extendedDepthOffset) / extendedDepthSlotsPerTarget);

        return (ModTarget) (((int) target - depthTargetOffset) / depthSlotsPerTarget);
    }

    /** The modulator whose assignment a depth target scales. */
    [[nodiscard]] static constexpr ModulationSourceId depthSourceOf(const ModTarget target) noexcept
    {
        if ((int) target >= extendedDepthOffset)
            return (ModulationSourceId) (depthSourceStride
                                         + (((int) target - extendedDepthOffset) % extendedDepthSlotsPerTarget)
                                               / maxAssignmentsPerPair);

        return (ModulationSourceId) (((int) target - depthTargetOffset) % depthSlotsPerTarget / maxAssignmentsPerPair);
    }

    /** Which of its modulator's assignments on the base target a depth target scales, 0-based. */
    [[nodiscard]] static constexpr int depthOccurrenceOf(const ModTarget target) noexcept
    {
        const int base = (int) target >= extendedDepthOffset ? extendedDepthOffset : depthTargetOffset;

        return ((int) target - base) % maxAssignmentsPerPair;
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
