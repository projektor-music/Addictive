/*
  ==============================================================================

    HarmonicChainState.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Generate/Overtone/Inserts/InsertLibrary.h"

//==============================================================================
/**
    The harmonic chain's topology: which effect occupies each insert block, what order the blocks are
    processed in, and which of each block's three targets are engaged.

    Exists so that the block/position split has exactly one implementation. A block is an identity
    that owns eight parameters and three toggles; a position is where that block currently sits in
    the processing order. Placing, removing and reordering each touch a different combination of the
    two, and getting any of those combinations wrong is invisible until a producer discovers their
    automation is driving the wrong effect -- so it is worth a class rather than several call sites
    reaching into two registries.

    Threading: message thread only. Every mutator writes a host parameter or a domain-state entry,
    and setValueNotifyingHost() is not safe to call from the audio thread. The engine reads the same
    three domain-state entries directly through its own handles; it never goes through this class.

    Ownership & lifetime: holds references to both registries and resolves handles out of one at
    construction, so an instance must not outlive the processor that owns them. Cheap enough to
    construct that a caller may simply keep one for as long as it needs it.

    Out-of-range block and position indices are ignored rather than clamped or asserted -- a UI
    reaching in with a stale index during a rebuild should do nothing, not silently rewrite block 0.
*/
class HarmonicChainState
{
public:
    /**
        Resolves the three chain entries and caches the handles.

        @param domainStateRegistry  Holds the occupant, order and target-enable entries. Must outlive
                                    this object.
        @param parameterRegistry    Holds the forty block parameters. Must outlive this object.
        @param generatorIndex       Which generator's chain this edits, 0-based.
    */
    HarmonicChainState(DomainStateRegistry& domainStateRegistry, ParameterRegistry& parameterRegistry,
                       int generatorIndex = 0);

    /** How many insert blocks the chain has, occupied or not. */
    static constexpr int slotCount = DomainStateConfigs::chainSlotCount;

    /** The occupant value meaning "nothing is placed here". Never a valid effect type. */
    static constexpr int emptyOccupant = 0;

    /** How many targets a block has: volume, phase and ratio. */
    static constexpr int targetCount = DomainStateConfigs::chainTargetCount;

    /**
        One of a block's three targets, as an index into the strided target-enable entry.

        An enum rather than three methods, so a face laying out three identical columns can loop
        over them instead of naming each one three times over.
    */
    enum class Target
    {
        Volume = DomainStateConfigs::chainTargetVolumeLane,
        Phase  = DomainStateConfigs::chainTargetPhaseLane,
        Ratio  = DomainStateConfigs::chainTargetRatioLane
    };

    /**
        Which effect type occupies `block`, or emptyOccupant if it is empty.

        Returns emptyOccupant for an out-of-range block, so a caller iterating a stale index range
        sees empty slots rather than reading past the entry.

        @param block The block's 0-based index.
    */
    [[nodiscard]] int getOccupant(int block) const;

    /**
        Puts effect type `insertType` into `block`, replacing whatever was there.

        Does not touch the order list: a block keeps the position it already had, because placing an
        effect is not a reordering gesture. Does not touch the block's parameters either -- they are
        already at their defaults if the block was empty, and a replacement placing over a live
        effect is the caller's decision to make loudly rather than this class's to clean up quietly.

        Ignored entirely if `block` is out of range or `insertType` is emptyOccupant; removing is
        remove()'s job and doing it through here would hide the depth reset.

        @param block      The block's 0-based index.
        @param insertType The effect type to place, never emptyOccupant.
    */
    void place(int block, int insertType);

    /**
        As place(), then writes `description`'s parameter defaults and clears the options.

        @param block       The block's 0-based index.
        @param insertType  The effect type to place, never emptyOccupant.
        @param description What that type is.
    */
    void place(int block, int insertType, const InsertDescription& description);

    /**
        Empties `block` and resets everything that block owned: its eight parameters, its three
        target toggles, its bypass and its options.

        The reset is the point. A depth is a property of the effect occupying the block, not of the
        block itself, so a depth outliving its effect would be an amount of nothing being applied --
        and the same reasoning covers the five generic parameters and the three toggles, all of which
        describe an effect that is no longer there. The parameters are reset through their own
        declared defaults rather than to a literal zero, so the two cannot drift apart.

        There is no undo for this, and that is a known consequence of the rule rather than an
        oversight.

        @param block The block's 0-based index.
    */
    void remove(int block);

    /**
        Whether `target` is engaged on `block`.

        True for an out-of-range block, which is what a fresh entry holds -- a stale index reads as
        "nothing is being suppressed" rather than as a target silently switched off.

        @param block  The block's 0-based index.
        @param target Which of the three targets to ask about.
    */
    [[nodiscard]] bool isTargetEnabled(int block, Target target) const;

    /**
        Engages or disengages `target` on `block`.

        A disengaged target's depth reaches the engine as exactly 0 while its parameter keeps the
        value the user set, which is the whole reason the toggles exist rather than the face simply
        zeroing a depth.

        @param block   The block's 0-based index.
        @param target  Which of the three targets to set.
        @param enabled The new state.
    */
    void setTargetEnabled(int block, Target target, bool enabled);

    /**
        Which block is processed at `position`, counting from the right end of the chain.

        Returns the position itself for an out-of-range position, which is what the identity
        permutation would have held -- a stale index reads as "unmoved" rather than as garbage.

        @param position The 0-based position in processing order.
    */
    [[nodiscard]] int getBlockAtPosition(int position) const;

    /**
        Where `block` currently sits in processing order.

        @param block The block's 0-based index.
    */
    [[nodiscard]] int getPositionOfBlock(int block) const;

    /**
        Moves `block` to `position`, sliding everything between them along by one.

        Permutes the order list and writes no parameter at all, which is the entire reason the
        indirection exists: a producer's automation lane points at a block, and a block's parameters
        do not move when the block does.

        A rotation rather than a swap, because a drag reads as "put this here and let the rest close
        up" -- a swap would fling whatever occupied the target across the bar to where the dragged
        slot came from, which is not what the pointer said.

        Ignored if either index is out of range, or if the block already sits at that position.

        @param block    The block's 0-based index.
        @param position The 0-based position in processing order to move it to.
    */
    void moveBlockToPosition(int block, int position);

    /** Whether block `block`'s Phase Cycles toggle is on; false out of range. */
    [[nodiscard]] bool isPhaseCyclesOn(int block) const;

    /** Turns block `block`'s Phase Cycles toggle on or off; out of range does nothing. */
    void setPhaseCyclesOn(int block, bool on);

    /** Whether `block` is bypassed; false out of range. */
    [[nodiscard]] bool isBypassed(int block) const;

    /** Bypasses `block` or brings it back, keeping every setting; out of range does nothing. */
    void setBypassed(int block, bool bypassed);

    /** Block `block`'s option in `lane`; 0 out of range. */
    [[nodiscard]] int getOption(int block, int lane) const;

    /** Sets it; out of range does nothing. */
    void setOption(int block, int lane, int value);

    /** Block `block`'s five parameter values and its options, for a preview or an editor graph. */
    [[nodiscard]] InsertParams readParams(int block) const;

private:
    /** True if `index` addresses a real block or position. */
    [[nodiscard]] static bool isInRange(int index) noexcept;

    /** Resets one parameter to the default it was declared with, notifying the host. */
    void resetParameterToDefault(const juce::String& parameterID) const;

    // Both registries are held by reference rather than copied out of: the occupant and order values
    // are live state that a preset load rewrites underneath this object, so caching them here would
    // hand out values that were true when this was constructed.
    int generator = 0;
    DomainStateRegistry& domainState;
    ParameterRegistry& parameters;

    // Resolved once at construction. Handles stay valid for the registry's whole lifetime by design,
    // so there is nothing to re-resolve and no failure path after this point.
    DomainStateRegistry::Handle occupantHandle;
    DomainStateRegistry::Handle orderHandle;
    DomainStateRegistry::Handle targetEnableHandle;
    DomainStateRegistry::Handle phaseCyclesHandle;
    DomainStateRegistry::Handle bypassHandle;
    DomainStateRegistry::Handle optionsHandle;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicChainState)
};
