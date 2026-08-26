/*
  ==============================================================================

    DomainStateRegistry.h
    Created: 26 Aug 2026 9:06:56pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "DomainStateConfigs.h"

#include <atomic>
#include <memory>
#include <unordered_map>
#include <vector>

//==============================================================================
/**
    Holds every domain-state value in the plugin and is the one object the editor, the engines and
    serialization reach them through.

    This is the sibling of ParameterRegistry for the modulatable-only tier, and an architectural
    boundary rather than a convenience wrapper for the same reason: storage is private, so there is
    exactly one way to change a value and exactly one place a change can be observed from.

    The unit of state is an ENTRY, which is always an array. A scalar is an entry of one element. Each
    element is `stride` floats wide, addressed as (element, lane) -- so a breakpoint curve is one entry
    of N points rather than three arrays that must agree about their length.

    Call order: the entry set is built at construction and nothing is added, removed or resized
    afterwards. That is what makes a Handle permanently valid, and it is deliberate rather than
    inherited -- ParameterRegistry is fixed at construction because a host's parameter list is fixed for
    a plugin instance's life, and that reason does not transfer here, since domain state is invisible to
    the host.

    Threading: every read is safe from any thread including audio, and allocates nothing. resolve() is
    the one exception and is message-thread only -- it is a string lookup. Every write is message thread
    only and is NOT real-time safe; that is not an oversight to be fixed later, since a modulation path
    running at audio rate must not write base values at all.

    Ownership & lifetime: the processor owns exactly one registry. Every Handle vended here is an index
    into it and is meaningful only for as long as this object lives, so a registry must outlive anything
    holding one.

    Deliberately not handled: undo. Every mutation funnels through set(), which is the precondition for
    adding it later as one function rather than a search across every call site -- but nothing records a
    transaction today.
*/
class DomainStateRegistry
{
public:
    // Kind, DefaultGenerator and EntryDeclaration live in DomainStateConfigs, because the layout
    // builder there has to name them to state a declaration. Aliasing them in keeps the include
    // direction one-way and lets callers spell them off this class, where they are used.
    using Kind = DomainStateConfigs::Kind;
    using DefaultGenerator = DomainStateConfigs::DefaultGenerator;
    using EntryDeclaration = DomainStateConfigs::EntryDeclaration;

    /**
        An opaque, stable reference to one entry.

        Resolved once from a string ID and kept for the lifetime of the registry: entries are fixed at
        construction, so a handle can never be invalidated. Default-constructs invalid, which is the
        only state isValid() reports false for, and which every accessor on the registry tolerates.

        Copyable and comparable by value; it holds no pointer and does not keep the registry alive.
    */
    class Handle
    {
    public:
        Handle() = default;

        [[nodiscard]] bool isValid() const noexcept { return index >= 0; }

        bool operator==(const Handle&) const = default;

    private:
        friend class DomainStateRegistry;

        explicit Handle(int entryIndex) noexcept : index(entryIndex) {}

        // An index into the registry's entry vector, not an identifier of its own -- two handles from
        // two registries are indistinguishable, which is why nothing here dereferences one.
        int index = -1;
    };

    /**
        Builds the plugin's real entry set from the declared layout and materialises every default.

        Allocates. Message thread, at plugin construction. Every entry starts at its default with an
        active count equal to its element count.
    */
    DomainStateRegistry();

    /**
        As above, from a caller-supplied layout instead of the declared one.

        The test seam, and the only reason it exists: the shipping layout holds two booleans, so the
        shapes this class is built around -- a formula-defaulted array, a stride-3 curve -- cannot be
        exercised against it. Production code uses the no-argument constructor and never this one.

        @param declarations the complete entry set, in allocation order. A declaration whose ID repeats
                            an earlier one is kept as an entry but is unreachable by resolve(), which
                            finds the first. elementCount and stride below 1 are clamped up to 1.
    */
    explicit DomainStateRegistry(std::vector<EntryDeclaration> declarations);

    /**
        The handle for `id`, or an invalid handle if it was never declared.

        Message thread. Allocates -- a string lookup. Call it once and keep the result: this is the one
        function on this class that must never reach the audio thread.
    */
    [[nodiscard]] Handle resolve(const juce::String& id) const;

    //==============================================================================
    // Reads. Safe from any thread including audio, and allocate nothing. Every one of them tolerates
    // an invalid handle or an out-of-range index by returning a benign value rather than asserting --
    // a UI holding a stale handle must not be able to fault the audio thread.

    /**
        One value, in plain (not normalised) units.

        @param handle  a handle from resolve(); an invalid one returns 0.0f.
        @param element 0 .. getElementCount() - 1. Out of range returns 0.0f.
        @param lane    0 .. getStride() - 1. Out of range returns 0.0f.
    */
    [[nodiscard]] float get(Handle handle, int element, int lane = 0) const noexcept;

    /** How many logical elements this entry holds. 1 for a scalar; 0 for an invalid handle. */
    [[nodiscard]] int getElementCount(Handle handle) const noexcept;

    /** How many floats make one logical element. 1 for an ordinary array; 0 for an invalid handle. */
    [[nodiscard]] int getStride(Handle handle) const noexcept;

    /** What this entry's values mean. Kind::Float for an invalid handle, which is the neutral reading. */
    [[nodiscard]] Kind getKind(Handle handle) const noexcept;

    /** The plain-unit range every write is clamped to. An empty range at 0 for an invalid handle. */
    [[nodiscard]] juce::Range<float> getRange(Handle handle) const noexcept;

    /**
        How many of the elementCount elements are currently meaningful.

        Below getElementCount() only for a variable-length entry -- a curve using 8 of a possible 16
        points. A fixed-length entry leaves it at its element count for its whole life. Elements at or
        past this index still hold readable values; they simply do not count.
    */
    [[nodiscard]] int getActiveCount(Handle handle) const noexcept;

    /**
        This entry's change counter, bumped once by every write.

        Compare for INEQUALITY only. It wraps, and that is deliberate rather than tolerated: a watcher
        stores the last value it saw and tests whether it differs, never whether it is greater, so a
        wrap is indistinguishable from any other change. 0 for an invalid handle.
    */
    [[nodiscard]] std::uint32_t getVersion(Handle handle) const noexcept;

    //==============================================================================
    // Writes. Message thread only, and none of them are real-time safe.

    /**
        The one write path in the plugin, and the invariant this class is built around.

        Every mutation of domain state goes through here. Storage is private specifically so that stays
        true, because a single choke point is what keeps undo a later one-function change instead of a
        search across every call site. Do not add a second writer.

        Clamps `plainValue` to the entry's range and bumps the version exactly once, whether or not the
        stored value actually changed -- a write that lands on the value already there is still a write,
        and suppressing the bump would make "nothing happened" and "it was set back" indistinguishable.

        An invalid handle or an out-of-range index does nothing at all, including not bumping a version.

        @param handle     a handle from resolve().
        @param element    0 .. getElementCount() - 1.
        @param plainValue the new value in plain units; clamped, not rejected.
        @param lane       0 .. getStride() - 1.
    */
    void set(Handle handle, int element, float plainValue, int lane = 0);

    /**
        Sets how many elements are meaningful, clamped to 0 .. getElementCount(), and bumps the version.

        Does not touch any value: shrinking an entry and growing it back leaves the elements outside the
        old count exactly as they were.
    */
    void setActiveCount(Handle handle, int count);

    /**
        Restores one entry to its declared defaults and bumps its version once.

        A copy of the array materialised at construction, not a re-evaluation of the generator, so it
        costs the same for a 512-element formula as for a scalar constant. Also restores the active
        count to the entry's element count.
    */
    void resetToDefault(Handle handle);

    /**
        resetToDefault() for every entry, each bumping its own version.

        What a fresh instance holds, and what a failed load falls back to.
    */
    void resetAllToDefault();

private:
    /**
        One entry's complete state.

        `values` and `defaults` are both sized elementCount * stride and are never resized -- the whole
        set is built at construction and nothing is added afterwards. `defaults` is materialised from
        the generator once, at construction, so a reset is a copy rather than elementCount indirect
        calls, and is therefore cheap enough for the tolerance rules a preset load leans on.

        Neither copyable nor movable, because its atomics are neither. That is why the registry holds
        these behind unique_ptr rather than by value.
    */
    struct Entry
    {
        juce::String id;
        Kind kind = Kind::Float;
        int elementCount = 1;
        int stride = 1;
        float rangeMin = 0.0f;
        float rangeMax = 1.0f;

        std::vector<std::atomic<float>> values;
        std::vector<float> defaults;

        // The one count that cannot disagree with itself: the whole reason a curve is one strided
        // entry rather than parallel position/value/tension arrays plus a length nothing enforces.
        std::atomic<int> activeCount { 0 };

        // Bumped by every write, and the only thing a watcher compares. Wrapping is harmless: readers
        // test for inequality against the last value they saw, never for ordering.
        std::atomic<std::uint32_t> version { 0 };
    };

    /** Builds every entry from `declarations` and materialises its defaults. The shared constructor body. */
    void build(const std::vector<EntryDeclaration>& declarations);

    /** The entry a handle names, or nullptr if the handle is invalid or out of range. Allocation-free. */
    [[nodiscard]] Entry* entryFor(Handle handle) const noexcept;

    // unique_ptr rather than by value because Entry holds atomics, so the vector could not reallocate
    // even if it wanted to. Handles are indices into this and stay valid for this object's lifetime.
    std::vector<std::unique_ptr<Entry>> entries;

    // Built once alongside the entries. The only thing that touches strings after construction, which
    // is what confines the string cost to resolve().
    std::unordered_map<juce::String, int> idToIndex;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DomainStateRegistry)
};
