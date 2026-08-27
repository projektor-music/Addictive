# The domain-state layer

**Status: FINISHED 2026-08-27. All five chapters done.** Left in `docs/plans/` for the developer's own
review and manual archiving. The next plan in the sequenced set,
`docs/plans/2026-08-25_oscillator-output-module.md`, is no longer blocked.

- **Last completed:** Chapter 5 — the glossary's three new terms and its extended tier entry, the two
  binding conventions (single write path, polling), two `lessons.md` entries, and **P1** marked resolved
  in the design-session doc.
- **What shipped:** four source files (`DomainStateConfigs.h`, `DomainStateRegistry.h`/`.cpp`,
  `DomainStateWatcher.h`/`.cpp`), `PresetSerializer`'s `ValueTree`-taking overloads, the processor and
  editor wiring, and three unit suites totalling 24 tests. Whole unit suite passes; the null tests are
  bit-identical; the screenshot suite is unchanged.
- **What it deliberately did not do:** the harmonic arrays are still on the APVTS, `ParameterEditable`
  is still hard-typed to `juce::RangedAudioParameter*` (so a domain-state control cannot be
  right-clicked yet), and there is no modulation router — the layer only reserves for one (DS10). All
  three are stated in the design record and in the mirrored docs.
- **Chapter 4's divisor rule was wrong as written, and the correction is the one behavioural change
  this chapter made to the plan** (decided 2026-08-27). The step said to update `lastSeenVersion` on
  every tick and fire only on a gate tick; taken literally a divisor-4 watch fires only if the version
  moves during the one tick in four when the gate is open, and every change on the other three is
  absorbed into `lastSeenVersion` and never delivered — so a divisor above 1 delivers almost nothing.
  The divisor now gates the version *read*: a skipped tick leaves `lastSeenVersion` alone, so a change
  arriving on tick 1 is still found on tick 4. Nothing is lost, writes inside one window coalesce into
  one callback, and a divisor-4 watch does a quarter of the reads. The developer chose it over a dirty
  flag (identical delivery, but every watch pays a full-rate read regardless of its divisor).
- **`timerCallback()` is public** (decided 2026-08-27). The chapter's snippet had it private under
  `private juce::Timer`, which its own test step cannot reach. The developer chose exposing the
  override over a public `poll()` that `timerCallback()` forwards to, or friending the test class.
- **The editor has no accessor for the watcher.** The step said to "vend it to children that need it"
  and no child needs one yet — nothing reads domain state. Consumers will be handed it by constructor
  injection, the way `ParameterRegistry` already is, so a getter today would be dead public surface.
- **`ChangedCallback` is a named alias for `std::function<void()>`**, not a convenience.
  `check_comments.py`'s declaration regex stops at the `)` inside the template argument, so a
  `std::function<void()>` parameter reads as undocumented — one `param-name-mismatch` finding on an
  otherwise correct header. The alias is the same shape `DomainStateConfigs::DefaultGenerator` uses.
- **Previously completed:** Chapter 3 — `PresetSerializer`'s tree-taking overloads, the registry's
  `writeInto()`/`readFrom()`/`LoadResult`, the processor wiring, and
  `DomainStateSerializationTests.cpp` (14 tests). Whole unit suite passes; the null tests are
  bit-identical (RMS diff 0.000000 on all three cases), which is what proves the changed state path
  is audio-neutral.
- **Two things Chapter 3 settled that the plan did not specify.** (a) A load writes through the
  class's own public `set()`/`setActiveCount()`/`resetToDefault()` rather than reaching storage
  directly, so the single-write-path invariant has no exception on the day it is written into
  `conventions.md`; the cost is one version bump per element on a large array, which coalesces to one
  refresh under polling anyway. (b) The stride is deliberately not written to the tree — a load
  checks the blob length against `savedCount * currentStride * sizeof(float)`, so a stride change
  surfaces as a length mismatch, and a separately stored stride could only ever disagree with the
  blob it describes.
- **JUCE round-trips a binary property through XML by itself**, under a `base64:`-prefixed attribute
  name (`NamedValueSet::setFromXmlAttributes`). The plan expected to rely on `var`'s base64
  stringification; the real mechanism is better, since the property comes back as binary rather than
  as a string. `readBlob()` still accepts a bare base64 string, so a hand-authored plain-text fixture
  can carry one — that is the only reason the string branch exists.
- **`DomainStateRegistry` gained a second constructor** (decided 2026-08-26):
  `explicit DomainStateRegistry(std::vector<EntryDeclaration>)`, with the no-argument one delegating
  to it. Purely a test seam. Chapter 1's own test list demands a formula-defaulted array and a
  stride-3 entry, and the shipping layout is two booleans — so without it the stride, the thing the
  storage design was specifically reworked to provide, would ship untested. The developer chose it
  over declaring those shapes as real entries (pre-declaring state nothing owns) or trimming the
  tests. **Chapter 3's tolerance-rule tests should use the same seam** — a count mismatch and a
  wrong-length blob both need shapes the real layout does not have either.
- **Chapters 1 and 2 run in the opposite order to the one written below** (decided 2026-08-26, before
  either was started). Chapter 1's constructor builds its entries from Chapter 2's layout, and its tests
  need real entries with real defaults, so nothing about the registry could compile, be tested or be
  committed before the layout existed. The developer chose swapping the two over folding them into one
  commit (too large a diff) or decoupling the registry from its layout (it would stop mirroring
  `ParameterRegistry`, which the plan deliberately copies). Both chapters keep their own step list,
  verification and scoped commit.
- **`Kind` and `DefaultGenerator` moved from `DomainStateRegistry` to `DomainStateConfigs`** (same
  decision, same day). Chapter 2's layout builder has to name a kind and a generator to state a
  declaration, so declaring them on the registry would have forced `DomainStateConfigs.h` to include
  `DomainStateRegistry.h` while the registry includes the configs back — circular, and the reverse of
  the one-way direction `ParameterRegistry` → `ParameterConfigs` already uses. **Chapter 1 must
  therefore alias them back in** (`using Kind = DomainStateConfigs::Kind;` and likewise for
  `DefaultGenerator`), so every `DomainStateRegistry::Kind` in this plan's snippets stays valid.
- **Drift/blockers:** none known. Verified against the codebase 2026-08-26: `grep -ri "domain" src/`
  finds only unrelated prose in `HarmonicEditor`, `PresetSerializer` is four static functions over an
  APVTS, `ParameterEditable` is hard-typed to `juce::RangedAudioParameter*`, and there is no
  `juce::Timer` anywhere in `src/`.
- **Chapter 2's deferred verification is now closed.** It had none of its own — a header nothing
  includes is not compiled by MSVC even though CMake's glob lists it as a source. Chapter 1's build
  compiles it, and the whole unit suite passes.

**Where this came from.** `docs/plans/2026-08-25_overtone-generator-design.md`, decisions **DS1–DS13**
(Session 3). That file holds the *why* for every choice below, including the rejected alternatives —
read it before changing any decision here. This plan holds only the *what*.

**This is plan 1 of a sequenced set of two.** Plan 2 is
`docs/plans/2026-08-25_oscillator-output-module.md`, which is blocked on this one and says so in its own
banner. Do not start it first.

---

## Why this plan exists, and why it is first

The design session that settled the OvertoneGenerator (D1–D12, W1–W5, O1–O2) hit a wall recorded as
**P1**: *"There is no domain-state infrastructure at all."* Nothing in `src/` holds, serializes or
modulates non-APVTS state. That single gap blocks four separate parts of the settled design — D6's
512×3 arrays, D7/D8's per-insert target toggles, D9's breakpoint curves, and **O1's mute and polarity**,
which is why the output module cannot ship as designed.

The developer's decision was to build the layer now rather than ship the module volume-only: *"we are
going to need it and it will only get more expensive to implement later."* That promoted this system
ahead of both of D12's placeholder blocks.

**What this plan deliberately does not do.** It does not design the modulation router (DS10 records only
what the layer reserves for one). It does not move the harmonic arrays off APVTS. It does not touch
`ParameterEditable` or the typed-input popup — DS13 puts that refactor with the plan that moves the
arrays, where it has a real consumer and can be verified by right-clicking a bar.

---

## Files to be touched

**Created:**

| File | What |
|---|---|
| `src/Core/Parameters/DomainStateConfigs.h` | The layout: ids, kinds, lengths, strides, ranges, default generators, and the tree/property name constants. Header-only, mirroring `ParameterConfigs.h`. |
| `src/Core/Parameters/DomainStateRegistry.h` / `.cpp` | The registry: entries, handles, reads, the single write choke point, version counters, defaults, reset, and serialization. |
| `src/Core/Parameters/DomainStateWatcher.h` / `.cpp` | The polling timer that turns version counters into UI callbacks. |
| `src/Tests/UnitTests/DomainStateRegistryTests.cpp` | Entry model, handles, defaults, reset, versions, clamping. |
| `src/Tests/UnitTests/DomainStateSerializationTests.cpp` | Round-trip, and one test per DS8 tolerance rule. |
| `docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md` | Mirrored design-reasoning doc. |
| `docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md` | Mirrored design-reasoning doc. |
| `docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md` | Mirrored design-reasoning doc. |

**Modified:**

| File | What |
|---|---|
| `src/Core/Serialization/PresetSerializer.h` / `.cpp` | Add `ValueTree`-taking overloads; reimplement the existing APVTS-taking functions in terms of them. No behaviour change for existing callers. |
| `src/PluginProcessor.h` / `.cpp` | Own a `DomainStateRegistry`; augment the copied tree in `getStateInformation()`, consume it in `setStateInformation()`; vend the registry. |
| `src/PluginEditor.h` / `.cpp` | Own the `DomainStateWatcher` (DS12: it lives and dies with the window). |
| `docs/structure.md` | Four new source files, two new test files. |
| `docs/glossary.md` | `domain-state entry`, `handle`, `stride`, and the third parameter kind D6 established. |
| `docs/conventions.md` | The write-choke-point invariant (DS9) and the polling convention (DS5/DS12). |
| `docs/lessons.md` | Via `scripts/manage_lessons.py` — the `callAsync` allocation finding and the `parameterIndex >= 0` assertion finding. |
| `docs/human-documentation/src/Core/Serialization/PresetSerializer.md` | Its stated "pure transformation of an APVTS someone else owns" framing changes. |
| `docs/plans/2026-08-25_overtone-generator-design.md` | Tick P1 as addressed once this lands. |

**Not touched, deliberately:** `ParameterEditable`, `ParameterPopupComponent`, `KnobComponent`,
`TextLabelDraggableComponent`, `HarmonicEditor`, `OvertoneEngine`.

---

## Chapter 1 — The registry core

This is the layer's whole substance: a fixed set of entries, each an array of `std::atomic<float>`, each
reachable through a stable handle resolved once from a string. Everything else in this plan is either a
declaration feeding it (Chapter 2), a way to persist it (Chapter 3) or a way to notice it changed
(Chapter 4).

**Design pattern:** a registry with opaque handles — the same architectural role `ParameterRegistry`
plays for APVTS, and deliberately the same shape, so a reader who understands one understands the other.
`ParameterRegistry`'s doc calls itself *"an architectural boundary rather than a convenience wrapper"*;
this is its sibling for the modulatable-only tier.

**Systems it touches:** none yet. Chapter 1 has no dependency on the processor, the editor, JUCE's
parameter classes or the engine. That is what makes it testable in isolation.

**Contract once done:** anything holding a `DomainStateRegistry&` can resolve an id to a handle, read any
element from any thread including audio, write from the message thread, ask what changed, and reset to
defaults.

**Conventions that apply:** `docs/conventions.md` → "Code comments" (a `/** */` at every declaration
stating the caller's contract; the six dimensions — threading/RT, call-order, ownership, units,
invariants, deliberately-not-handled — stated only where they apply). Threading and invariants both
genuinely apply here, so state them.

### The types

```cpp
class DomainStateRegistry
{
public:
    // Kind now LIVES in DomainStateConfigs (decided 2026-08-26 -- see Status), so it is aliased in
    // rather than declared here. The full /** */ block explaining it sits at its declaration; do not
    // write a second copy here.
    using Kind = DomainStateConfigs::Kind;

    /**
        An opaque, stable reference to one entry.

        Resolved once from a string id and kept for the lifetime of the registry -- entries are fixed at
        construction (DS4), so a handle can never be invalidated. Default-constructs invalid, which is
        the only state isValid() reports false for.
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
        int index = -1;
    };

    // Aliased in for the same reason as Kind above.
    using DefaultGenerator = DomainStateConfigs::DefaultGenerator;
```

### The entry

```cpp
private:
    /**
        One entry's complete state.

        `values` and `defaults` are both sized elementCount * stride and are never resized -- the whole
        set is built at construction and nothing is added afterwards (DS4). `defaults` is materialised
        from the generator once, at construction, so resetToDefault() is a copy rather than 512 indirect
        calls (DS11).
    */
    struct Entry
    {
        juce::String id;
        Kind kind = Kind::Float;

        /** How many logical elements. A scalar is 1; the harmonic arrays are Constants::harmonicAmount. */
        int elementCount = 1;

        /** How many floats make one logical element. 1 for an ordinary array; 3 for a breakpoint curve. */
        int stride = 1;

        float rangeMin = 0.0f;
        float rangeMax = 1.0f;

        std::vector<std::atomic<float>> values;
        std::vector<float> defaults;

        /**
            How many of the elementCount elements are currently meaningful.

            Only ever less than elementCount for a variable-length entry -- a curve with 8 of a possible
            16 points. Fixed-length entries leave it at elementCount forever. This is the field that
            makes DS3's stride worth having: one count that cannot disagree with itself.
        */
        std::atomic<int> activeCount { 0 };

        /**
            Bumped by every write. The only thing DomainStateWatcher compares.

            Wrapping is harmless and deliberate: a watcher stores the last value it saw and tests for
            inequality, never for ordering, so a wrap looks like an ordinary change.
        */
        std::atomic<std::uint32_t> version { 0 };
    };

    // unique_ptr because std::atomic is neither copyable nor movable, so the vector could not reallocate
    // even if it wanted to. Handles are indices into this and stay valid for the object's lifetime.
    std::vector<std::unique_ptr<Entry>> entries;
    std::unordered_map<juce::String, int> idToIndex;
```

### The public surface

```cpp
public:
    /** Builds the complete entry set from DomainStateConfigs and materialises every default. Allocates. */
    DomainStateRegistry();

    /**
        The handle for `id`, or an invalid handle if it was never declared.

        Message thread. Allocates (a string lookup). Call it once and keep the result -- this is the one
        function on this class that must never reach the audio thread.
    */
    [[nodiscard]] Handle resolve(const juce::String& id) const;

    // --- reads: safe from any thread, including audio. Allocate nothing. ---

    /**
        One value, in plain (not normalised) units.

        @param handle  a handle from resolve(); an invalid one returns 0.0f rather than asserting.
        @param element 0 .. getElementCount() - 1. Out of range returns 0.0f.
        @param lane    0 .. getStride() - 1. Out of range returns 0.0f.
    */
    [[nodiscard]] float get(Handle handle, int element, int lane = 0) const noexcept;

    [[nodiscard]] int getElementCount(Handle handle) const noexcept;
    [[nodiscard]] int getStride(Handle handle) const noexcept;
    [[nodiscard]] Kind getKind(Handle handle) const noexcept;
    [[nodiscard]] juce::Range<float> getRange(Handle handle) const noexcept;

    /** How many elements are currently meaningful; see Entry::activeCount. */
    [[nodiscard]] int getActiveCount(Handle handle) const noexcept;

    /** This entry's change counter. Compare for inequality only -- it wraps. @see DomainStateWatcher. */
    [[nodiscard]] std::uint32_t getVersion(Handle handle) const noexcept;

    // --- writes: message thread only. ---

    /**
        The ONE write path, and the invariant this class is built around (DS9).

        Every mutation in the plugin goes through here. Storage is private specifically so that stays
        true, because it is what makes undo a later one-function change instead of a search across every
        call site. Do not add a second writer.

        Clamps to the entry's range. Bumps the version exactly once. Message thread only -- it is not
        RT-safe and is not intended to become so; an audio-rate modulation path must not write base
        values at all (DS10).
    */
    void set(Handle handle, int element, float plainValue, int lane = 0);

    /** Sets how many elements are meaningful; clamped to 0 .. getElementCount(). Bumps the version. */
    void setActiveCount(Handle handle, int count);

    /** Restores one entry to its declared defaults and bumps its version. A copy, not a re-evaluation. */
    void resetToDefault(Handle handle);

    /** resetToDefault() for every entry. What a fresh instance holds, and what a failed load falls back to. */
    void resetAllToDefault();
```

### Steps

- [x] Create `DomainStateRegistry.h`/`.cpp` via `python scripts/new_file.py --name DomainStateRegistry --type cpp --dest src/Core/Parameters`.
- [x] Alias `Kind` and `DefaultGenerator` in from `DomainStateConfigs`, and declare `Handle` and the
      private `Entry` exactly as above. Do not re-declare `Kind`/`DefaultGenerator` — a second copy of
      either would make the include direction circular.
- [x] Implement construction: build every entry from the Chapter 2 layout, size `values`/`defaults` to
      `elementCount * stride`, evaluate the generator once per (element, lane) into `defaults`, copy
      `defaults` into `values`, and set `activeCount` to `elementCount`.
- [x] Implement `resolve()` and every read accessor. Every one returns a benign value for an invalid
      handle or an out-of-range index rather than asserting — a UI holding a stale handle must not crash
      the audio thread.
- [x] Implement `set()`, `setActiveCount()`, `resetToDefault()`, `resetAllToDefault()`. Memory ordering:
      value stores `relaxed`, then `version.fetch_add(1, std::memory_order_release)`; readers load values
      `relaxed`. State that ordering in a `//` comment in the body — it is implementation, not contract.
- [x] Write `src/Tests/UnitTests/DomainStateRegistryTests.cpp`: a resolved handle round-trips; an
      unresolved id yields an invalid handle; `get` clamps out-of-range reads to 0; `set` clamps to range;
      `set` bumps the version by exactly one; `resetToDefault` restores the saw formula for a
      generator-declared entry; `setActiveCount` clamps; a stride-3 entry addresses its lanes
      independently.
- [x] Run `python scripts/run_unit_tests.py --filter DomainStateRegistry`.
- [x] Run `python scripts/check_comments.py --details` and confirm 0 findings (`src/` has been at 0 since
      2026-07-26, so anything here is a regression, not a backlog).
- [x] Write `docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md` per
      `docs/human-documentation/_process.md`, sourcing its reasoning from DS1–DS5 and DS9–DS11.
      Also restore the link to it in `DomainStateConfigs.md`'s Related docs — that bullet is
      deliberately unlinked prose today, because linking a file that did not exist yet would have
      failed `check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Chapter 2 — The layout declaration

Separating *what exists* from *the machinery that holds it* is the same split `ParameterConfigs.h` and
`ParameterRegistry` already make, and for the same reason its own doc gives: the registry building the
entries and the UI displaying them can both read the same numbers *"without either owning the other's
representation."*

**Why the entries declared here are the output module's, when this plan does not build the module.** A
layout with nothing in it cannot be tested, and serialization tests need real entries with real defaults.
Declaring O1's two booleans here makes Chapters 1 and 3 verifiable end to end; plan 2 then only has to
build UI and engine wiring against entries that already exist and already persist.

**Following existing precedent on ids, not §16.** `ParameterConfigs.h` states it plainly: *"IDs are flat
and carry no section prefix, so they are unique only as long as there is one generator."* There is still
one generator, so this file does the same. §16's eight-slot pre-allocation is a real future change to
both files at once, and is out of scope here — noted in Known issues rather than half-built.

```cpp
namespace DomainStateConfigs
{
    /** Type name of the domain-state node attached to the APVTS state tree. Part of the saved state. */
    inline juce::String domainStateTreeID = "DOMAINSTATE";

    /** Type name of one entry's node, and the property names inside it. All part of the saved state. */
    inline juce::String entryNodeID       = "ENTRY";
    inline juce::String entryIdProperty   = "id";
    inline juce::String entryValueProperty = "value";   // scalars only (DS7)
    inline juce::String entryDataProperty  = "data";    // multi-element entries only (DS7)
    inline juce::String entryCountProperty = "count";
    inline juce::String entryActiveProperty = "active";

    /**
        The layout version stamped on every save.

        Written always, read by nothing yet -- §12's preset version-gating is a whole-preset decision that
        has not been made, and gating this node alone would leave a preset half-checked (DS8). Bump it
        when an entry's meaning changes, not when one is added.
    */
    inline juce::String versionProperty = "version";
    inline constexpr int layoutVersion = 1;

    /** The oscillator's output mute. Boolean, false by default -- a new patch is audible. */
    inline juce::String oscMuteID = "osc_mute";

    /**
        The oscillator's output polarity invert. Boolean, false by default.

        Stored as domain state rather than an APVTS parameter under the glossary's tier rule: it is a
        boolean, and a boolean needs threshold/gate semantics once modulated. See O1.
    */
    inline juce::String oscPolarityID = "osc_polarity";
}
```

### Steps

- [x] Create `src/Core/Parameters/DomainStateConfigs.h` (header-only; use
      `python scripts/new_file.py --name DomainStateConfigs --type header --dest src/Core/Parameters`).
- [x] Declare the tree/property constants and the two entry ids above, each with a `/** */` block. Include
      the file-level block explaining the ParameterConfigs parallel and the flat-id precedent.
- [x] Add the layout builder the registry's constructor consumes — a single function returning the list of
      `(id, kind, elementCount, stride, rangeMin, rangeMax, defaultGenerator)` declarations, so the entry
      set exists in exactly one place.
- [x] Declare `osc_mute` and `osc_polarity` as `Kind::Bool`, `elementCount 1`, `stride 1`, range `0..1`,
      generator `[](int, int) { return 0.0f; }`.
- [x] Update `docs/structure.md` — for `DomainStateConfigs.h` only; `DomainStateRegistry` is Chapter 1's,
      and is added by that chapter's own `docs/structure.md` step.
- [x] Write `docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`. Both 0.
- [x] Commit, scoped to this chapter.

---

## Chapter 3 — Serialization

The layer is worthless if a patch does not survive a session reload, and this is the chapter with the
most stated rules to get right — DS7's split encoding and all four of DS8's tolerance rules.

**The correction that shapes this chapter.** DS1 originally claimed `PresetSerializer` needed no change.
That was amended in the design doc once this plan was written: JUCE's `copyState()` doc names
`getStateInformation` as exactly the case where the state may be reached from a non-message thread, so
mutating `apvts.state` in place before packing would be a data race. **The tree must be copied first,
then augmented.** What genuinely survives unchanged is the representation, the packed/plain-text split,
and every existing fixture and test.

**Design pattern:** a pure transformation in both directions, on a tree the caller owns — the same shape
`PresetSerializer` already has, extended to take a `ValueTree` rather than only an APVTS.

**Contract once done:** a domain-state value written before a save is the value read after the matching
load; a preset missing the node loads with every entry at its default and says so.

### The encoding (DS7)

```xml
<DOMAINSTATE version="1">
  <ENTRY id="osc_mute"     value="0"/>
  <ENTRY id="osc_polarity" value="1"/>
  <ENTRY id="harmonic_volume" count="512" active="512" data="q6uqPmZmZj7NzEw+..."/>
</DOMAINSTATE>
```

- `elementCount * stride == 1` → a readable `value` property.
- otherwise → `count`, `active`, and one `data` property holding a `juce::MemoryBlock` of
  `elementCount * stride` little-endian `float`s. A `var` holding a `MemoryBlock` stringifies through
  `toBase64Encoding()` (`juce_Variant.cpp:440`), so XML round-trips need no encoder of our own.

### The tolerance rules (DS8) — one unit test each

| Situation | Behaviour |
|---|---|
| Entry in the layout, absent from the tree | reset to default; `entriesDefaulted++` |
| Entry in the tree, absent from the layout | ignored |
| `count` disagrees with the layout's element count | copy `min()`, remainder to default; `entriesDefaulted++` |
| `data` blob is the wrong byte length, or unparseable | reset to default; `entriesMalformed++` |
| The `DOMAINSTATE` node is absent entirely | `resetAllToDefault()`; every entry counted as defaulted |

### The new surface

```cpp
// DomainStateRegistry
    /**
        The outcome of a readFrom(), so a caller can tell a clean load from a partial one.

        Deliberately not the silence PresetSerializer's own doc flags as a defect -- "a corrupt preset is
        indistinguishable from one that loaded". Nothing acts on this yet; it exists so something can.
    */
    struct LoadResult
    {
        int entriesRestored = 0;
        int entriesDefaulted = 0;
        int entriesMalformed = 0;
        [[nodiscard]] bool ok() const { return entriesMalformed == 0; }
    };

    /** Replaces any existing DOMAINSTATE child of `parentState` with the current values. Message thread. */
    void writeInto(juce::ValueTree& parentState) const;

    /** Restores from `parentState`'s DOMAINSTATE child per the tolerance rules. Message thread. */
    LoadResult readFrom(const juce::ValueTree& parentState);
```

```cpp
// PresetSerializer -- added; existing APVTS-taking functions stay and are reimplemented over these.
    static juce::MemoryBlock savePacked(const juce::ValueTree& state);
    static juce::ValueTree   parsePacked(const void* data, int sizeInBytes);   // invalid tree on failure
    static void              saveXmlFile(const juce::ValueTree& state, const juce::File& file);
    static juce::ValueTree   parseXmlFile(const juce::File& file);
```

### The processor wiring

```cpp
void AddictiveAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // copyState() first, then augment: a host may call this off the message thread, and mutating
    // apvts.state in place would race the message thread. JUCE's own docs name this exact case.
    auto tree = registry.getAudioProcessorValueTreeState().copyState();
    domainState.writeInto(tree);
    destData = PresetSerializer::savePacked(tree);
}

void AddictiveAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    auto tree = PresetSerializer::parsePacked(data, sizeInBytes);

    if (! tree.isValid())
        return;

    domainState.readFrom(tree);
    registry.getAudioProcessorValueTreeState().replaceState(tree);
}
```

### Steps

- [x] Add the `ValueTree`-taking overloads to `PresetSerializer`, and reimplement the four existing
      APVTS-taking functions in terms of them. Run `python scripts/run_unit_tests.py --filter PresetSerializer`
      **before** touching anything else, to prove the existing behaviour is unchanged.
- [x] Add `LoadResult`, `writeInto()` and `readFrom()` to `DomainStateRegistry`, implementing DS7's split
      encoding.
- [x] Implement the five tolerance rules, each counted into `LoadResult`.
- [x] Own a `DomainStateRegistry` in `PluginProcessor` and add the getter; wire `getStateInformation()` and
      `setStateInformation()` exactly as above.
- [x] Write `src/Tests/UnitTests/DomainStateSerializationTests.cpp`: a scalar round-trips as a readable
      property; a multi-element entry round-trips through the blob; a stride-3 entry round-trips with its
      `active` count; **one test per tolerance rule**; the version property is present and equals
      `layoutVersion`.
- [x] Run `python scripts/run_unit_tests.py` (whole suite — this chapter changes shared serialization).
- [x] Update `docs/human-documentation/src/Core/Serialization/PresetSerializer.md`: its "pure
      transformation of an APVTS someone else owns" framing is now "of a tree someone else owns", and the
      no-version-stamp gap is now half-closed.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Chapter 4 — The watcher

DS5 put the UI on polling rather than push notification, for a verified reason: `MessageManager::callAsync`
is a raw heap allocation per call (`juce_MessageManager.h:127`), and once the router writes domain state
from the audio thread, a marshalling listener becomes an RT violation per value per tick. Polling moves
that cost off the write path entirely and coalesces a 512-value preset load into one refresh.

**This is the plugin's first `juce::Timer`.** There is none anywhere in `src/`, and `BaseComponent` has no
periodic hook. Note also why the tempting cheaper answer does not work: JUCE only calls `paint()` when
something invalidates, so "check the version during repaint" would never fire without a timer to trigger it.

**Design pattern:** one central poller with per-consumer rate divisors, owned by the editor so it lives and
dies with the window (DS12) — a closed or headless instance runs no timer at all.

**Contract once done:** a consumer registers a handle, a divisor and a callback, and is called on the
message thread only when that entry's version has changed. Registration is keyed by an owner pointer so a
component can unregister everything it owns in its destructor.

```cpp
class DomainStateWatcher  : private juce::Timer
{
public:
    /**
        @param registry read for version counters only; must outlive this watcher.
    */
    explicit DomainStateWatcher(const DomainStateRegistry& registry);

    /** Stops the timer. Any watch still registered is dropped without being called. */
    ~DomainStateWatcher() override;

    /**
        Registers `onChanged` to be called whenever `handle`'s entry changes.

        Message thread only. The callback is invoked on the message thread, so an implementer needs no
        SafePointer and no marshalling -- which is the boilerplate this class exists to remove.

        @param owner      identifies the registrant for unwatchAll(); typically `this`. Not dereferenced.
        @param handle     the entry to watch. An invalid handle registers nothing.
        @param rateDivisor 1 checks every tick (~60 Hz); 4 checks every fourth (~15 Hz). Clamped to >= 1.
        @param onChanged  called when the version differs from the last seen value. Never called on
                          registration -- a consumer is expected to paint its initial state itself.
    */
    void watch(const void* owner, DomainStateRegistry::Handle handle, int rateDivisor,
               std::function<void()> onChanged);

    /** Removes every watch registered under `owner`. Call it from the owner's destructor. */
    void unwatchAll(const void* owner);

private:
    void timerCallback() override;

    struct Watch
    {
        const void* owner = nullptr;
        DomainStateRegistry::Handle handle;
        int rateDivisor = 1;
        std::uint32_t lastSeenVersion = 0;
        std::function<void()> onChanged;
    };

    const DomainStateRegistry& registry;
    std::vector<Watch> watches;
    int tickCounter = 0;

    /** ~60 Hz. The divisor, not this, is what a slow consumer changes. */
    static constexpr int baseIntervalMs = 16;
};
```

### Steps

- [x] Create `DomainStateWatcher.h`/`.cpp` in `src/Core/Parameters/`.
- [x] Implement `watch()`, `unwatchAll()` and `timerCallback()`. A watch fires only when
      `tickCounter % rateDivisor == 0` **and** the version differs. ~~update `lastSeenVersion` whether or
      not the divisor gate passed~~ — **corrected 2026-08-27**: the divisor gates the version *read*, so a
      skipped tick leaves `lastSeenVersion` alone. See the Status note above for why the original rule
      dropped changes.
- [x] Start the timer in the constructor, stop it in the destructor.
- [x] Own the watcher in `PluginEditor` and vend it to children that need it.
- [x] Add a unit test driving `timerCallback()` directly (do not wait on a real timer): a changed version
      fires exactly once; an unchanged one does not fire; a divisor of 4 fires at most every fourth tick;
      `unwatchAll` stops delivery.
- [x] Run `python scripts/run_unit_tests.py --filter DomainStateWatcher`.
- [x] Run `python scripts/run_screenshot_tests.py --details` — the editor now owns a timer, so confirm no
      idle-state UI regression. Capture a fresh baseline first if the current one does not look current.
- [x] Write `docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md`.
- [x] Update `docs/structure.md`.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Chapter 5 — Documentation the layer makes stale

Per `CLAUDE.md`, docs are updated in the same session as the change that made them stale, not batched.
Most of that is folded into the chapters above; this chapter is what is left over and is cross-cutting.

- [x] `docs/glossary.md` — add **domain-state entry**, **handle**, **stride**, and extend the existing
      *"Automatable-and-modulatable vs. modulatable-only"* entry with the **third kind** D6 established:
      bulk continuous array data is domain state however continuous and bounded each element is, because
      the tier rule's own budget rationale breaks down by an order of magnitude for arrays.
- [x] `docs/conventions.md` — record two settled rules: **(a)** domain-state storage is private and every
      write goes through `DomainStateRegistry::set()`; a second writer is a defect, because the single
      choke point is what keeps undo a one-function change (DS9). **(b)** UI learns about domain-state
      changes by polling a version counter through `DomainStateWatcher`, never by a listener callback on
      the writing thread (DS5).
- [x] `docs/lessons.md` via `python scripts/manage_lessons.py` — two entries, both non-obvious and both
      re-learnable the hard way: **(1)** `MessageManager::callAsync` heap-allocates per call
      (`juce_MessageManager.h:127`), so any "marshal to the message thread" listener is an RT violation on
      an audio-thread write path. **(2)** `beginChangeGesture()`/`endChangeGesture()` assert
      `parameterIndex >= 0` (`juce_AudioProcessorParameter.cpp:65-90`), so a `RangedAudioParameter` that
      was never added to a processor cannot be used as a UI-facing stand-in.
- [x] `docs/plans/2026-08-25_overtone-generator-design.md` — mark **P1** as resolved by this plan.
- [x] Run `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Known issues

*Appended to as work proceeds. First input to whatever plan comes next.*

- **§16's eight-slot pre-allocation is not done.** `DomainStateConfigs` follows `ParameterConfigs`' existing
  flat-id precedent ("unique only as long as there is one generator"). Making both files slot-aware is one
  change to two files and should happen together, not half here.
- **`LoadResult` is returned and dropped.** `setStateInformation()` ignores it, because nothing yet decides
  what a partial load should *do*. The value of having it now is that the information exists at all —
  `PresetSerializer`'s own doc flags its absence as a defect. Confirmed as built 2026-08-26.
- **A sixth tolerance case exists that the plan's table did not list:** a scalar entry whose node is present
  but carries no value property. It is counted malformed rather than defaulted, on the grounds that
  something wrote that node, so "absent" and "present but empty" are worth telling apart. Tested.
- **No undo.** DS9 shapes for it and deliberately does not build it. Adding it later is one function, on the
  condition that nothing has grown a second write path.
- **The watcher's divisor is per watch, not per entry**, so two consumers of one entry can poll at different
  rates and momentarily disagree. Harmless today; worth remembering when the measured views (W3/W5) arrive
  wanting ~60 Hz beside a mute button at ~15.
- **DS6's `EditableParameter` refactor is not here** (DS13). Right-clicking a domain-state control does
  nothing until the plan that moves the harmonic arrays lands it.
