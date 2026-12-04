/*
  ==============================================================================

    ModulationRouter.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <atomic>
#include <vector>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Util/Constants.h"

#include "Modulation/ModulatedRead.h"
#include "Modulation/ModulationSource.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================
/**
    The one thing that reads assignments, drives sources and resolves values.

    **Modulation resolves at READ and is never written back.** No parameter and no domain-state entry
    ever holds a modulated value: the base stays exactly where the user put it, and a consumer that
    wants the modulated number asks for it. That is what makes a modulated control still show what
    was dialled in, and what makes removing an assignment restore the sound with nothing to undo.

    **Every value moves on a fixed chunk grid, not on the host's block.** Sources advance
    `Constants::modulationChunkSamples` at a time from a counter the render owns, so one preset
    renders bit-identically at any buffer size -- which is the only thing that makes a null-test
    baseline portable between hosts.

    **A target's row is maxVoices + 1 wide.** The extra column is the voiceless read: a consumer with
    no voice of its own -- the harmonic cook, a UI marker -- reads the LAST-TRIGGERED voice's value.
    On a chord that is one voice's envelope standing in for all of them, which is wrong in the way a
    single shared spectrum is already wrong, and is the same compromise rather than a new one.

    Threading: the constructor, prepare(), addSource() and the assignment and strip calls are message
    thread. beginBlock(), advanceChunk(), noteOn(), noteOff() and readFor() are audio thread and
    allocate nothing. publishedValue() is safe from either.

    Ownership & lifetime: holds both registries and every source by reference, and must outlive none
    of them. The pointers a ModulatedRead carries are fixed for this object's life, so a consumer
    resolves once and never again.
*/
class ModulationRouter
{
public:
    /** The voice index a consumer with no voice of its own passes to ModulatedRead::valueFor(). */
    static constexpr int voicelessIndex = Constants::maxVoices;

    /**
        Resolves every declared ModTarget to its read location.

        Throws std::runtime_error if a declared target names a parameter or entry that does not exist,
        which is what turns deleting a parameter out from under a target into a startup failure rather
        than a modulation that silently does nothing.

        A target with no binding at all -- one whose owner has not been built yet -- is not an error
        and is simply not routable: readFor() answers an unresolved read, which reads as zero.

        @param registry    the automatable tier. Held by reference; must outlive this.
        @param domainState the bulk tier, and where the assignments themselves live. Same.
    */
    ModulationRouter(ParameterRegistry& registry, DomainStateRegistry& domainState);

    /** Clears every row and prepares every registered source. Message thread. */
    void prepare(double newSampleRate);

    /** Registers a source under its frozen id. Message thread, at construction. */
    void addSource(ModulationSourceId id, ModulationSource& source);

    //==============================================================================
    // Audio thread.

    /** Caches the block's transport and picks up any assignment change. Once per processBlock. */
    void beginBlock(const ModulationContext& context);

    /**
        Advances every source by `samples` and rewrites the resolved rows of every assigned target.

        Also advances the block's transport by `samples`, so a source reading the bar position sees it
        move within the block rather than once per block.

        @param samples the chunk length, 1 .. Constants::modulationChunkSamples.
    */
    void advanceChunk(int samples);

    /** Forwards to every source and records the last-triggered voice the voiceless read collapses to. */
    void noteOn(int voice);

    /** Forwards to every source and records `voice` as the last triggered, like noteOn(). */
    void noteOnContinuing(int voice, int fromVoice);

    /** Forwards to every source. */
    void noteOff(int voice);

    /**
        The cached route for `target`, resolved once and held by the consumer forever.

        @param target the value being read. One with no binding answers an unresolved read.
    */
    [[nodiscard]] ModulatedRead readFor(ModTarget target) const noexcept;

    //==============================================================================
    // Message thread.

    /**
        The bulk tier, for an interface surface that has to build an adapter over the assignment entry.

        The popup's depth field is the one caller: it edits one lane of one element of that entry,
        which needs the registry itself rather than anything this class wraps. Exposed here rather
        than threaded separately, for the reason the processor exposes both registries -- the router
        already holds it, and a second route to the same object is a second thing to keep in step.
    */
    [[nodiscard]] DomainStateRegistry& getDomainStateRegistry() const noexcept { return domainState; }

    /**
        One live assignment, read back out of the entry for the interface.

        A value copy rather than a reference into the entry, because the entry is five separate
        floats and a caller that read them one at a time could see half of a rewrite. The private
        Assignment below is the audio thread's own shape and stays private: this one is what a
        message-thread caller gets.
    */
    struct AssignmentInfo
    {
        ModulationSourceId source = ModulationSourceId::None;
        ModTarget target = ModTarget::None;
        float depth = 0.0f;
        bool bipolar = false;
        bool enabled = true;
    };

    /**
        The assignment at `index`, or a default-constructed one for an index out of range.

        Benign rather than asserting, for the reason a Handle's accessors are: a UI holding an index
        across a preset load is normal, and faulting on it would turn an ordinary race into a crash.

        @param index a 0-based index below getAssignmentCount().
    */
    [[nodiscard]] AssignmentInfo getAssignment(int index) const;

    /**
        How far `depth` moves `target` from where it currently sits, in that target's own units.

        The popup's precise reading, and the one thing a range alone cannot produce: a pitch depth
        has to read in semitones without the caller knowing what a semitone is, so the span is
        formatted through the target's own parameter.

        Measured from the CURRENT base rather than from the middle of the range, because a skewed
        range makes the same depth a different span depending on where the control sits -- which is
        the true answer rather than an inconvenience.

        Answers a bare number for a domain-state target, which has no parameter to format through.

        @param target the value being driven.
        @param depth  the assignment's signed depth, in the target's normalised space.
    */
    [[nodiscard]] juce::String nativeDepthText(ModTarget target, float depth) const;

    /**
        `target`'s UNMODULATED value, mapped into its own 0..1 space.

        The other half of what an on-control display needs: publishedNormalised() is where the value
        currently is, this is where the user left it, and the distance between them is what the
        display exists to show. Read live out of the value's own storage, so it follows an edit made
        anywhere without this being told.

        @param target the value being read.
    */
    [[nodiscard]] float baseNormalised(ModTarget target) const noexcept;

    /**
        `target`'s last resolved value mapped into its own 0..1 space, for a control drawing a marker.

        publishedValue() answers in plain units, which a widget cannot draw without knowing the
        target's range -- and the range lives here. This is the same number, normalised, so no
        consumer has to reach for a range it has no other use for.

        @param target the value being read.
    */
    [[nodiscard]] float publishedNormalised(ModTarget target) const noexcept;

    /**
        Adds an assignment, or adjusts `source`'s first one on `target`.

        Never adds a second entry for a pair that already has one, which is what makes an armed drag
        adjust its own modulator rather than stacking duplicates.

        @param source  which modulator drives it.
        @param target  which value it drives.
        @param depth   signed depth in the target's normalised space, clamped to -1..1.
        @param bipolar whether the source is read as -0.5..+0.5 rather than as 0..1, so that full
                       depth fills the target's whole range in either polarity.
        @returns the assignment's index, or -1 when every slot is taken.
    */
    int assign(ModulationSourceId source, ModTarget target, float depth, bool bipolar);

    /**
        Appends a new assignment even when `source` already drives `target`.

        @returns its index, or -1 when every slot is taken or the pair already holds ModulationTargets::maxAssignmentsPerPair.
    */
    int addAssignment(ModulationSourceId source, ModTarget target, float depth, bool bipolar);

    /** Sets whether the assignment at `index` reads its source bipolar; out of range does nothing. */
    void setAssignmentBipolar(int index, bool bipolar);

    /**
        Removes the assignment at `index`, closing the gap so the live ones stay a prefix.

        @param index a 0-based index below the live count. Out of range does nothing.
    */
    void removeAssignment(int index);

    /** The index of `source`'s first assignment onto `target`, or -1. */
    [[nodiscard]] int findAssignment(ModulationSourceId source, ModTarget target) const;

    /** The index of `source`'s `occurrence`-th assignment onto `target`, in list order, or -1. */
    [[nodiscard]] int findAssignment(ModulationSourceId source, ModTarget target, int occurrence) const;

    /** How many earlier assignments share assignment `index`'s modulator and target, which numbers its depth target; -1 out of range. */
    [[nodiscard]] int occurrenceOf(int index) const;

    /** How many assignments `source` holds on `target`. */
    [[nodiscard]] int countAssignments(ModulationSourceId source, ModTarget target) const;

    /** What the interface calls `target`, or an empty string for a target nothing has bound. */
    [[nodiscard]] juce::String targetName(ModTarget target) const;

    /** How many assignments are live, across every modulator and every target. */
    [[nodiscard]] int getAssignmentCount() const;

    /**
        Every target this router actually resolved, in binding order.

        Exists because the enum cannot be walked: a caller that wants to do something to all of them
        -- a test asserting each reads its base, a UI listing what is routable -- would otherwise have
        to restate the list and could restate it wrong.
    */
    [[nodiscard]] const std::vector<ModTarget>& getBoundTargets() const noexcept { return boundTargets; }

    /** One modulated target's Mod Matrix strip; the defaults are what a target with no strip element reads as. */
    struct StripInfo
    {
        ModTarget target = ModTarget::None;
        float amount = 1.0f;
        bool bypassed = false;
    };

    /** `target`'s strip, or the defaults for a target with no strip element. */
    [[nodiscard]] StripInfo getStrip(ModTarget target) const;

    /** The strip element holding `target`, or -1. */
    [[nodiscard]] int findStrip(ModTarget target) const;

    /**
        Sets `target`'s strip amount, clamped to 0..1, creating its element first when an older preset left none.

        Does nothing for a target with no assignment.
    */
    void setStripAmount(ModTarget target, float amount);

    /** Bypasses or restores `target`'s strip, with the same creation rule and no-op as setStripAmount(). */
    void setStripBypassed(ModTarget target, bool bypassed);

    /** Whether any assignment drives `target`. */
    [[nodiscard]] bool hasAssignments(ModTarget target) const;

    /** One card in display order: its target, its assignments in bar order and its strip element. */
    struct OrderedStrip
    {
        ModTarget target = ModTarget::None;
        std::vector<int> assignmentIndices;
        int stripElement = -1;

        bool operator==(const OrderedStrip&) const = default;
    };

    /** Removes every assignment onto `target`, then its strip. */
    void removeAllAssignmentsOn(ModTarget target);

    /**
        Every card in the Mod Matrix's order, which is strip-element order, each with its assignments in `barOrder`; a
        target with assignments but no element is not listed until ensureStripsForAssignments() runs.

        A modulator missing from `barOrder` ranks after every listed one by its id.

        @param barOrder the compact bar's modulators, left to right.
    */
    [[nodiscard]] std::vector<OrderedStrip> orderedStrips(const std::vector<ModulationSourceId>& barOrder) const;

    /** Appends an empty card for `target` unless it already has one. */
    void addStrip(ModTarget target);

    /** Appends an element for every assigned target that has none, in assignment order; a no-op when every one has. */
    void ensureStripsForAssignments();

    /**
        The value the audio thread last resolved for `target`, for the on-control marker.

        Answers the target's own base while nothing drives it, so a caller never has to ask whether
        the number it got was resolved or stale.

        @param target the value being read.
    */
    [[nodiscard]] float publishedValue(ModTarget target) const noexcept;

    /** `source`'s playhead, as ModulationSource::getPlayheadPosition() states it; -1 for a source never added. Any thread. */
    [[nodiscard]] float playheadFor(ModulationSourceId source) const noexcept;

private:
    /** One target's resolved row is this wide: one column per voice, plus the voiceless column. */
    static constexpr int rowWidth = Constants::maxVoices + 1;

    /**
        Where one target's value lives and what range it lives in, resolved once at construction.

        One struct for both tiers rather than two lists, because everything downstream of the resolve
        treats them identically: the accumulation is in normalised space, so all it needs is a range
        and somewhere to read the base from. `isDomainState` decides only which of the two read paths
        the base comes through, and whether the result is quantised.
    */
    struct TargetBinding
    {
        /**
            Where an unmodulated read comes from: the value's own storage, in whichever tier holds it.

            Both tiers hand out a const pointer to the live value, so a consumer reading an
            unmodulated target sees a change the instant it is made -- which a per-block copy would
            not, and a consumer that never calls beginBlock() would not see at all.
        */
        const std::atomic<float>* base = nullptr;

        DomainStateRegistry::Handle entry;

        // Null for a domain-state target, which has no parameter to format through. Kept so the
        // popup's depth row can read a depth in the target's OWN units without knowing what those
        // units are -- the one thing a range alone cannot answer.
        const juce::RangedAudioParameter* parameter = nullptr;

        // What the interface calls this target: the parameter's own name, or the label an entry's control shows.
        juce::String displayName;

        juce::NormalisableRange<float> range;
        DomainStateRegistry::Kind kind = DomainStateRegistry::Kind::Float;
        bool isDomainState = false;
    };

    /** One row of the assignment entry, read into a shape the audio thread can walk cheaply. */
    struct Assignment
    {
        ModulationSourceId source = ModulationSourceId::None;
        ModTarget target = ModTarget::None;
        float depth = 0.0f;
        bool bipolar = false;
        bool enabled = true;

        // Which copy of its (source, target) pair this is, so the audio thread can find its depth binding.
        int occurrence = 0;
    };

    /** Binds `target` to an automatable parameter, throwing if that parameter does not exist. */
    void bindParameter(ModTarget target, const juce::String& parameterID);

    /** Binds `target` to a domain-state entry shown as `displayName`, throwing if that entry does not exist. */
    void bindEntry(ModTarget target, const juce::String& entryID, const juce::String& displayName);

    /** Binds `target` to element `element` of a domain-state entry shown as `displayName`, throwing if that entry does not exist. */
    void bindEntryElement(ModTarget target, const juce::String& entryID, int element, const juce::String& displayName);

    /** The binding index for `target`, or -1 for a target nothing has bound. */
    [[nodiscard]] int indexFor(ModTarget target) const noexcept;

    /** The registered source for `id`, or nullptr. */
    [[nodiscard]] ModulationSource* sourceFor(ModulationSourceId id) const noexcept;

    /** One binding's base value, whichever tier holds it. */
    [[nodiscard]] float baseValueOf(const TargetBinding& binding) const noexcept;

    /** Re-reads the assignment entry into the spare buffer and flips to it. Audio thread. */
    void refreshAssignments();

    /** Writes one assignment's five lanes, leaving the active count to the caller. Message thread. */
    void writeAssignment(int index, ModulationSourceId source, ModTarget target, float depth,
                         bool bipolar, bool enabled);

    /** Rebuilds sourceActive from the order entry and the assignments in `buffer`, the first `count` of them. Audio thread. */
    void refreshActiveSources(const std::array<Assignment, Constants::maxModulationAssignments>& buffer, int count) noexcept;

    /** Re-reads the strip entry into the per-binding amount and bypass arrays. Audio thread. */
    void refreshStrips() noexcept;

    /** Seeds `binding`'s row with its base in normalised space. Audio thread. */
    void seedRow(int binding) noexcept;

    /** Which kind of binding one accumulate pass writes. */
    enum class Pass { Depths, Amounts, Reals };

    /**
        Adds every live, un-bypassed assignment onto `pass`'s kind of binding into its row, scaled by amountFor(),
        with a real assignment's depth read through depthFor(). Audio thread.
    */
    void accumulate(Pass pass) noexcept;

    /** Clamps, maps back to plain units, quantises a discrete target and publishes, for every binding in `driven`. Audio thread. */
    void finaliseRows(const std::vector<int>& driven) noexcept;

    /** What `binding`'s depths are multiplied by for `voice`. Audio thread. */
    [[nodiscard]] float amountFor(int binding, int voice) const noexcept;

    /** Whether `binding` is an amount target's. */
    [[nodiscard]] bool isAmountBinding(int binding) const noexcept
    {
        return (size_t) binding >= realBindingCount && (size_t) binding < depthBindingStart;
    }

    /** Whether `binding` is a depth target's. */
    [[nodiscard]] bool isDepthBinding(int binding) const noexcept { return (size_t) binding >= depthBindingStart; }

    /** Binds every real binding's amount target, named "<name> Amount" with a 0..1 range. Constructor only. */
    void bindAmountTargets();

    /** Binds a depth target for every real binding, source and occurrence, ranged -1..1. Constructor only, after bindAmountTargets(). */
    void bindDepthTargets();

    /** The depth `source`'s `occurrence`-th assignment onto real `binding` applies for `voice`: its depth binding's resolved value when driven, else `plain`. */
    [[nodiscard]] float depthFor(int binding, ModulationSourceId source, int occurrence, int voice, float plain) const noexcept;

    /** The index into depthBindingFor and depthBases of real `binding`'s depth for `source`'s `occurrence`-th assignment. */
    [[nodiscard]] static size_t depthSlotOf(size_t binding, int source, int occurrence) noexcept
    {
        return binding * (size_t) ModulationTargets::routerDepthSlotsPerTarget
             + (size_t) source * (size_t) ModulationTargets::maxAssignmentsPerPair + (size_t) occurrence;
    }

    /** Appends an assignment after the strip, lanes first and count last; -1 when every slot is taken. Message thread. */
    int appendAssignment(ModulationSourceId source, ModTarget target, float depth, bool bipolar);

    /** Rewrites every assignment and strip on `from` to `to`. Message thread. */
    void retarget(ModTarget from, ModTarget to);

    /** Whether `target` is a real value rather than an amount or a depth. */
    [[nodiscard]] static constexpr bool isRealTarget(ModTarget target) noexcept
    {
        return ! ModulationTargets::isAmountTarget(target) && ! ModulationTargets::isDepthTarget(target);
    }

    /** Removes every assignment onto every occurrence's depth target of each of `sources` on the real `target`. Message thread. */
    void removeDepthAssignments(ModTarget target, const std::vector<ModulationSourceId>& sources);

    /** Removes the assignment at `index` and closes the gap, leaving every strip alone. Message thread. */
    void removeAssignmentRaw(int index);

    /** Drops `target`'s strip once nothing is assigned to it. Message thread. */
    void pruneStripIfUnassigned(ModTarget target);

    /** Appends a strip for `target` at full amount and live; does nothing when the entry is full. Message thread. */
    void appendStrip(ModTarget target);

    /** Removes the strip element at `index`, closing the gap. Message thread. */
    void removeStripAt(int index);

    ParameterRegistry& registry;
    DomainStateRegistry& domainState;

    DomainStateRegistry::Handle assignmentEntry;
    DomainStateRegistry::Handle stripEntry;
    DomainStateRegistry::Handle orderEntry;

    // The offset table: a target NUMBER indexes it, and it holds that target's binding index or -1.
    // Dense over the number space rather than a map, because the lookup is on the audio thread and
    // the whole table is about 18,400 ints, still cheaper than a hash on the audio thread.
    std::vector<int> bindingIndexForTarget;

    std::vector<ModTarget> boundTargets;
    std::vector<TargetBinding> bindings;

    // How many bindings are real targets; every binding at or above this index is an amount or depth target.
    size_t realBindingCount = 0;

    // A real binding's amount binding index, sized realBindingCount.
    std::vector<int> amountBindingFor;

    // Each real binding's strip amount, mirrored here by refreshStrips() so an amount binding has a fixed base to point at.
    // Allocated once before the amount bindings take pointers into it, and never resized.
    std::vector<std::atomic<float>> amountBases;

    // The amount bindings with at least one live assignment, resolved before drivenBindings.
    std::vector<int> drivenAmountBindings;

    // Index of the first depth binding; amount bindings sit between realBindingCount and this.
    size_t depthBindingStart = 0;

    // Per real binding, source and occurrence, the depth binding scaling that assignment, or -1. Indexed by depthSlotOf().
    std::vector<int> depthBindingFor;

    // Each (real binding, source, occurrence) assignment's plain depth, mirrored by refreshAssignments() so a depth binding has a fixed base.
    // Allocated once before the depth bindings take pointers into it, and never resized.
    std::vector<std::atomic<float>> depthBases;

    // The depth bindings with at least one live assignment, resolved before every other kind.
    std::vector<int> drivenDepthBindings;

    // The depth slots and bindings the last rebuild wrote, because a full clear would cost every target on the audio thread.
    std::vector<size_t> writtenDepthSlots;
    std::vector<int> countedBindings;

    // Allocated in the CONSTRUCTOR rather than in prepare(), because a ModulatedRead points straight
    // into these: a consumer that resolved before the first prepare() would be left holding freed
    // memory by the resize. Their sizes are known from the binding table, which never changes.
    // One row of rowWidth floats per binding, laid out flat rather than as a vector of vectors: a
    // consumer holds a pointer into it forever, so it has to be one allocation that never moves.
    std::vector<float> resolved;

    /** How many live assignments drive each binding. What every consumer's read branches on. */
    std::vector<std::atomic<int>> assignmentCounts;

    /** Each binding's last resolved voiceless value, for the UI's on-control marker. */
    std::vector<std::atomic<float>> published;

    // Which bindings have at least one live assignment, so a chunk costs what is assigned rather than
    // what exists. Rebuilt only when the assignment list changes, never per chunk.
    std::vector<int> drivenBindings;

    // Per binding, written and read only on the audio thread, sized once at construction.
    std::vector<float> stripAmounts;
    std::vector<std::uint8_t> stripBypassed;

    // Two assignment arrays and a flip, so a rebuild never leaves advanceChunk() walking a
    // half-written list. Both buffers are members rather than allocations, because the rebuild runs
    // on the audio thread -- which is also why a mutex is not available here.
    std::array<std::array<Assignment, Constants::maxModulationAssignments>, 2> assignmentBuffers {};
    std::array<int, 2> assignmentCountsPerBuffer {};
    std::atomic<int> liveBuffer { 0 };

    // The version the live buffer was built from, so beginBlock() re-reads only when it has moved.
    std::uint32_t assignmentVersion = 0;
    std::uint32_t stripVersion = 0;
    std::uint32_t orderVersion = 0;
    bool hasReadAssignments = false;

    // One slot per declared ModulationSourceId, None included, so an id indexes this directly and no
    // call site has to subtract one.
    static constexpr int sourceSlotCount = ModulationTargets::sourceIdCount;

    std::array<ModulationSource*, sourceSlotCount> sources {};

    // Which sources advanceChunk() runs: every listed modulator and every assignment's source, true until the first rebuild.
    std::array<bool, sourceSlotCount> sourceActive;

    ModulationContext context;

    // Needed because advanceChunk() has to carry the block's bar position forward itself: a host
    // reports one position per block, and a phase read per chunk needs one per chunk.
    double sampleRate = 44100.0;

    // Which voice the voiceless column copies. Zero before anything is played, so a value read before
    // the first note is voice 0's rather than indeterminate.
    int lastTriggeredVoice = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulationRouter)
};
