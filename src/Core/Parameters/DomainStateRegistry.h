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
#include "ParameterScope.h"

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
    the one exception and is message-thread only -- it is a hash lookup with string comparison. Every
    write is message thread only and is NOT real-time safe; that is not an oversight to be fixed later,
    since a modulation path running at audio rate must not write base values at all.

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

        Message thread only, and the one function on this class that must never reach the audio path.
        Call it once and keep the result.

        It does NOT necessarily allocate, which is worth stating because the obvious assumption is
        wrong: handed one of the DomainStateConfigs ID constants it performs no allocation at all --
        juce::String is reference-counted, so binding the parameter copies nothing, and the map lookup
        allocates nothing either. What allocates is BUILDING an id, the way a per-index parameter name
        has to be. The reason to keep it off the audio path is therefore its cost -- hashing a string
        and comparing it -- rather than a malloc, and that reason does not go away.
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

    /**
        A read-only pointer straight at one value's storage, for a consumer that reads it constantly.

        The escape hatch from get()'s per-read bounds check, and nothing more: it hands out a CONST
        pointer, so this class's single-write-path invariant is untouched -- there is still exactly
        one function that can change a value, and it is still set(). What a caller gains is the right
        to skip the handle and index validation on a path that has already done it once.

        Returns nullptr rather than a dangling address for an invalid handle or an out-of-range
        index, which is the same benign answer every other read here gives.

        The pointer stays valid for this registry's whole life: entries are allocated at construction
        and never resized. It does NOT report changes -- a reader that needs to know something moved
        watches the entry's version counter, exactly as it would without this.

        @param handle  a handle from resolve(); an invalid one returns nullptr.
        @param element 0 .. getElementCount() - 1. Out of range returns nullptr.
        @param lane    0 .. getStride() - 1. Out of range returns nullptr.
    */
    [[nodiscard]] const std::atomic<float>* getRawPointer(Handle handle, int element,
                                                          int lane = 0) const noexcept;

    /**
        What one value would be restored to, in plain units.

        Read out of the array materialised at construction rather than by re-running the generator,
        so it costs the same as an ordinary get() and is safe wherever get() is. It is the per-value
        counterpart of resetToDefault(): that restores a whole entry, this answers what one control
        bound to one element resets to.

        @param handle  a handle from resolve(); an invalid one returns 0.0f.
        @param element 0 .. getElementCount() - 1. Out of range returns 0.0f.
        @param lane    0 .. getStride() - 1. Out of range returns 0.0f.
    */
    [[nodiscard]] float getDefault(Handle handle, int element, int lane = 0) const noexcept;

    /** The ID `handle` was resolved from, or empty for an invalid handle. */
    [[nodiscard]] juce::String getId(Handle handle) const;

    /** How many logical elements this entry holds. 1 for a scalar; 0 for an invalid handle. */
    [[nodiscard]] int getElementCount(Handle handle) const noexcept;

    /** How many floats make one logical element. 1 for an ordinary array; 0 for an invalid handle. */
    [[nodiscard]] int getStride(Handle handle) const noexcept;

    /** What this entry's values mean. Kind::Float for an invalid handle, which is the neutral reading. */
    [[nodiscard]] Kind getKind(Handle handle) const noexcept;

    /** Whether changing this entry marks its preset modified. True for an invalid handle, which is the neutral reading. */
    [[nodiscard]] bool countsAsEdit(Handle handle) const noexcept;

    /** The plain-unit range every write is clamped to. An empty range at 0 for an invalid handle. */
    [[nodiscard]] juce::Range<float> getRange(Handle handle) const noexcept;

    /**
        How many of the elementCount elements are currently meaningful.

        Below getElementCount() only for a variable-length entry -- a curve using 8 of a possible 16
        points. A fixed-length entry leaves it at its element count for its whole life. Elements at or
        past this index still hold readable values; they simply do not count.

        A fresh or reset entry holds whatever its declaration asked for; see EntryDeclaration's own
        defaultActiveCount.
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
        count to the entry's DECLARED default -- which is its element count for every entry that does
        not say otherwise, and is fewer for a variable-length one such as a curve.
    */
    void resetToDefault(Handle handle);

    /**
        resetToDefault() for every entry, each bumping its own version.

        What a fresh instance holds, and what a failed load falls back to.
    */
    void resetAllToDefault();

    /**
        Restores every entry in `scope` to its declared defaults, leaving every other entry untouched.

        The per-component counterpart of resetAllToDefault(), and it restores exactly what that would
        -- values AND active counts -- for the entries it covers. That second half is not a detail: an
        entry's default active count is separate from its values (the remap curve declares 16 elements
        and 2 live points), and a reset that restored only the values would leave a curve with sixteen
        live points where a fresh one has two.

        Message thread only, like every other write here.

        @param scope which component's entries to restore.
    */
    void resetScopeToDefault(ParameterScope scope);

    //==============================================================================
    // Serialization. Message thread only, and a pure transformation in both directions of a tree the
    // caller owns -- this class never holds one.

    /**
        The outcome of a readFrom(), so a caller can tell a clean load from a partial one.

        Deliberately not the silence the packed-preset path reports, where a corrupt preset is
        indistinguishable from one that loaded. Nothing acts on this yet; it exists so that something
        can, and so that a test can assert which tolerance rule fired rather than only that nothing
        crashed.

        The three counts always sum to the number of entries the read covered, since every one of them is
        restored, defaulted or found malformed exactly once.
    */
    struct LoadResult
    {
        int entriesRestored = 0;
        int entriesDefaulted = 0;
        int entriesMalformed = 0;

        /** Whether every entry was understood -- not whether every entry was found. */
        [[nodiscard]] bool ok() const { return entriesMalformed == 0; }
    };

    /** Whether `parentState` carries `handle`'s entry, which is how a state from before that entry existed is told apart. */
    [[nodiscard]] bool hasEntryIn(const juce::ValueTree& parentState, Handle handle) const;

    /**
        Replaces any existing domain-state child of `parentState` with the current values.

        Removes before appending, so calling it on a tree that already carries a domain-state node
        (an APVTS whose state came from a load) leaves exactly one. An invalid tree is left alone.

        A single-float entry is written as a readable text property; anything larger is written as
        one packed little-endian float blob plus its element and active counts. The split is by
        readability: a scalar in a preset is worth being able to hand-edit, and a 512-element array
        is not. The stride is NOT written -- a stride change is detected on load as a blob-length
        mismatch, since the length is a product of the two.
    */
    void writeInto(juce::ValueTree& parentState) const;

    /**
        Restores from `parentState`'s domain-state child, tolerating every way it can disagree.

        Entries are matched by ID, so an entry that has been added since the tree was written loads
        at its default and an entry that has been removed is ignored. Nothing here throws or
        asserts: a preset written by a different build is a normal input, not an error.

        Every value it restores goes through this class's own set()/setActiveCount()/resetToDefault(),
        rather than reaching storage directly, so the single-write-path invariant holds through a
        load as well. That is what would let a load participate in undo later.
    */
    LoadResult readFrom(const juce::ValueTree& parentState);

    /** Every entry declared with `scope`, in declaration order. */
    [[nodiscard]] std::vector<Handle> getHandles(ParameterScope scope) const;

    /** Every entry, in declaration order. */
    [[nodiscard]] std::vector<Handle> getAllHandles() const;

    /** writeInto() restricted to `handles`; replaces any existing domain-state child exactly as writeInto() does. */
    void writeEntriesInto(juce::ValueTree& parentState, const std::vector<Handle>& handles) const;

    /**
        readFrom() restricted to `handles`; every other entry is untouched.

        With no domain-state child, only `handles` are reset. The three LoadResult counts sum to handles.size().
    */
    LoadResult readEntriesFrom(const juce::ValueTree& parentState, const std::vector<Handle>& handles);

    /** Appends every float of `handle` in element-major order, then its active count as a float. Any thread. */
    void appendValues(Handle handle, std::vector<float>& out) const;

    /** Appends `handle`'s default values and its default active count, in the order appendValues() uses. */
    void appendDefaultValues(Handle handle, std::vector<float>& out) const;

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
        ParameterScope scope = ParameterScope::Global;
        Kind kind = Kind::Float;
        int elementCount = 1;
        int stride = 1;
        float rangeMin = 0.0f;
        float rangeMax = 1.0f;
        bool countsAsEdit = true;

        std::vector<std::atomic<float>> values;
        std::vector<float> defaults;

        // What activeCount is restored to, materialised at construction the same way defaults are.
        // Equal to elementCount for every fixed-length entry, which is every entry that does not
        // declare otherwise.
        int defaultActiveCount = 1;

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

    /**
        Restores one entry from `domainStateNode` and counts the outcome into `result`.

        Exactly one of the three counts is incremented per call. Splitting this out of readFrom()
        is what keeps the five tolerance rules readable as five early returns rather than as nesting.

        @param handle          the entry to restore.
        @param domainStateNode the domain-state node, not the entry's own node -- this finds that.
        @param result          accumulated across every entry in one load.
    */
    void readEntry(Handle handle, const juce::ValueTree& domainStateNode, LoadResult& result);

    // unique_ptr rather than by value because Entry holds atomics, so the vector could not reallocate
    // even if it wanted to. Handles are indices into this and stay valid for this object's lifetime.
    std::vector<std::unique_ptr<Entry>> entries;

    // Built once alongside the entries. The only thing that touches strings after construction, which
    // is what confines the string cost to resolve().
    std::unordered_map<juce::String, int> idToIndex;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DomainStateRegistry)
};
