# DomainStateRegistry.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The layout it is built from: [`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md).
- Its sibling for the automatable tier, whose shape this deliberately copies: [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md).
- The tier rule that decides which registry a value belongs in: [`docs/glossary.md#automatable-and-modulatable-vs-modulatable-only`](docs/glossary.md#automatable-and-modulatable-vs-modulatable-only).
- The one reader of its version counters: [`docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md).
- The container its node is packed into: [`docs/human-documentation/src/Core/Serialization/PresetSerializer.md`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md).
- Its owner, and the caller of both serialization functions: [`docs/human-documentation/src/PluginProcessor.md`](docs/human-documentation/src/PluginProcessor.md).
- [`docs/conventions.md`](docs/conventions.md) — the write-choke-point rule this class exists to enforce.

## Role
Holds every domain-state value in the plugin — a fixed set of entries, each an array of `std::atomic<float>` addressed as `(element, lane)` and reachable through an opaque `Handle` — is the only object that can change one, and reads and writes the whole set to a `ValueTree` so a preset carries it.

## Design reasoning

**The unit of state is an entry, which is always an array, and that shape is a compromise between three consumers pulling in different directions.** The typed-input popup right-clicks *one bar*, so element addressing is required. The modulation router wants targets it can *enumerate*, and 12,288 of them is absurd. Serialization wants *one blob per array*, not 1,536 properties. One entry per array with an index carried through addressing and notification is the only shape that serves all three; a scalar is simply an entry of one element, so there is no second species to maintain.

This is a change from the status quo rather than a preservation of it. Today each of the 1,024 harmonic sliders registers its own string-keyed `APVTS::Listener` and holds its own editable-parameter handle. Under this model `HarmonicEditor` will register two or three watches instead of 1,024.

*Rejected:* **uniform scalars, 512 entries per array** — it preserves today's wiring almost unchanged, but reproduces exactly the per-element arithmetic that made these values non-parameters in the first place. And **two explicit kinds, scalar and bulk-array** — closer to how the tier rule frames the problem, but it costs two APIs, two serialization paths and two router stories.

**Storage is private, and that is the class's whole point.** Every mutation in the plugin goes through `set()`. The value of a single choke point is not tidiness — it is that undo becomes a later one-function change instead of a search across every call site, and that a change has exactly one place it can be observed from. A second writer added anywhere silently costs both properties, with nothing to detect it. Undo is deliberately not built today; the shape that permits it is.

**`resolve()` does not allocate, and the contract said it did until 2026-08-27.** The original wording — *"Allocates -- a string lookup"* — was written from the obvious assumption and never measured. Handed one of the `DomainStateConfigs` ID constants it allocates nothing at all: `juce::String` is reference-counted so binding the parameter copies nothing, and the `unordered_map` lookup allocates nothing either. What allocates is *building* an id, which is what the harmonic parameter names do and is the actual shape of the 2026-08-19 bug this rule was inherited from. The rule itself survives unchanged — `resolve()` is message-thread only and must never reach the audio path — but for its **cost**, hashing and comparing a string, rather than for a malloc. Found by writing a unit test that asserted the wrong thing and watching it fail; the test now holds the corrected version, so the contract is measured rather than assumed.

**A `Handle` is an index, not a pointer, and it can never be invalidated.** The entry set is fixed at construction, so an index is permanently meaningful. This needed deciding on its own merits rather than being inherited: [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md) is fixed at construction because *a host's parameter list is fixed for the lifetime of a plugin instance*, and that reason does not transfer at all here, since domain state is invisible to the host. It was chosen anyway because pre-allocating everything is roughly 40 entries and 49 KB of harmonic storage across the vision's eight oscillator slots — nothing — and it buys the property the engine's contract already depends on: no path reaching the audio thread looks a value up by name.

*Rejected:* **dynamic registration** — nothing allocated for effects nobody instantiated, and the entry list would always describe what actually exists, but it needs synchronisation against audio-thread readers at every registration plus handle invalidation. And **pre-allocated capacity claimed at runtime** — the router would enumerate only real targets, at the cost of a claimed/unclaimed state on every entry.

**Every accessor tolerates an invalid handle and an out-of-range index by answering benignly, rather than asserting.** A UI component holding a stale handle must not be able to fault the audio thread. `get()` returns `0.0f`, the shape accessors return `0`, and a write that addressed nothing does nothing *including not bumping a version* — a change notification for a change that did not happen would be worse than the silent no-op, because a watcher would act on it.

**Version counters are the only change signal, and they are deliberately allowed to wrap.** A reader stores the last value it saw and tests whether it *differs*, never whether it is greater, so a wrap is indistinguishable from any ordinary change. One bump per write, whether or not the stored value actually moved: setting a value to what it already holds is still a write, and suppressing the bump would make "nothing happened" and "it was set back" indistinguishable. A reset is one bump for the whole entry rather than one per element — a per-element bump would cost 512 atomic read-modify-writes to deliver exactly the one callback a single bump delivers.

**The memory ordering is one release/acquire pair and nothing else.** Values are stored and loaded `relaxed`; the version is bumped with `release` and read with `acquire`. The version is the fence and the values ride behind it, so a reader that has seen a new version is guaranteed to see the writes that preceded it. A reader that has *not* is reading a value that was legal a moment ago — which is exactly what a poll-based UI and an audio thread both want, since neither has anything useful to do with a torn wait.

**Defaults are materialised into an array at construction, not kept as a callable.** "An entry has a default value" is false here: the saw the plugin must open on is `0.67f / (element + 1)` across 512 harmonics, and the phase series alternates, so a single float cannot express either. Evaluating the generator once into a stored array makes reset a copy — identical in cost for a constant and a formula, and cheap enough for the tolerance rules a preset load leans on, where every missing, mismatched or malformed entry resets. The cost is a second copy of each array (49 KB → 98 KB) and one `std::function` per entry, both at construction only.

*Rejected:* **store the generator and call it per reset** — one representation of a default with no copy to go stale, but 512 indirect calls per reset and a reset unusable from any path with timing constraints. And **a plain default float per entry** — the simplest declaration, but the saw formula moves outside the layer that owns the data, and the reset rule can then no longer restore it.

**A generated default is clamped to the entry's range, the same way a write is.** A generator is authored code and can be wrong; an unclamped default would leave an entry sitting at a value `set()` could never reach again, which is a state no amount of UI use could recover from.

**Degenerate shapes are clamped up rather than rejected.** An `elementCount` or `stride` below 1 becomes 1. An entry of zero elements would be a handle that resolves successfully and then answers nothing — a failure that looks like working code, and much harder to notice than a scalar that is obviously the wrong shape.

**There is a second constructor taking a declaration list, and it exists purely as a test seam.** The shipping layout is two booleans, so the two shapes this class was designed around — a formula-defaulted array and a strided entry — have no representative in it. Testing against the shipping layout alone would leave the stride, the thing the storage design was specifically reworked to provide, entirely unexercised. Production code uses the no-argument constructor and never sees the other.

*Rejected:* **declaring the missing shapes as real entries** so the shipping layout could be tested directly — it would pre-declare state nothing owns, reads or persists. And **trimming the tests to what two booleans can prove** — it ships the stride untested.

**Serialization is split by readability, not by size.** A single-float entry is written as a plain text property; anything larger becomes one packed little-endian float blob plus its element and active counts. A scalar in a preset is worth being able to read and hand-edit; 512 floats spread over 512 properties is neither readable nor cheap, and it is the shape that made these values non-parameters in the first place.

The blob needs no encoder here. JUCE writes a binary `var` as a `base64:`-prefixed XML attribute and decodes it back to binary on the way in, so the same property is base64 text in a readable fixture and binary everywhere else. That was verified through the real packed container rather than assumed, because the failure mode if it were false — a blob silently arriving as an unreadable string — would look exactly like a corrupt preset.

**The stride is deliberately not written.** A load checks the blob's length against `savedCount * currentStride * sizeof(float)`, so a stride change surfaces as a length mismatch. Storing the stride separately would add a second number that could disagree with the blob it describes, and there is no useful thing to do with that disagreement that the length check does not already do.

**A load tolerates every way a saved tree can disagree with the layout reading it, and says which way it did.** A preset written by a different build is a normal input, not an error: an entry missing from the tree loads at its default, an entry the layout no longer has is ignored, a length mismatch copies what fits and defaults the rest, and a blob of the wrong length resets the entry. `LoadResult` counts each outcome, so a test can assert *which* rule fired rather than only that nothing crashed. Nothing acts on the counts yet — the value of having them now is that the information exists at all, which is the exact gap the packed-preset path is criticised for elsewhere, where a corrupt preset is indistinguishable from one that loaded.

**A load writes through this class's own public write surface**, element by element, rather than reaching storage directly. That costs one version bump per element on a large array, which is nothing on the message thread and coalesces to a single refresh under polling anyway. What it buys is that the single-write-path invariant is true *including during a load* — so the convention has no exception on the day it was written, and a load could later participate in undo without being special-cased.

**`writeInto()` removes before appending.** A tree that came from a load already carries a domain-state node, so appending would leave two, and a subsequent load would silently read whichever `getChildWithName()` reached first.

**`Entry` is held behind `unique_ptr` rather than by value, and that is forced rather than chosen.** It holds `std::atomic` members, which are neither copyable nor movable, so the vector could not reallocate even if it wanted to. For the same reason `values` is constructed at its final size rather than resized — sizing it once is the only way it gets a size at all.

## History & evolution

**2026-09-13 — gained two readers, neither of which weakens the write path.** `getDefault()` answers what
one value would be restored to, for a control that resets on double-click and cannot ask the storage
without knowing which tier it is over. `getRawPointer()` hands out a **const** pointer straight at one
value, for the modulation router, whose consumers read a value constantly and have already validated the
handle once. Both are reads: there is still exactly one function that can change a value, and it is still
`set()`, which is the whole invariant privacy was protecting.

**Created 2026-08-26**, as the second file of the domain-state layer, immediately after [`DomainStateConfigs.h`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md). It has no history before that.

Its content comes from a design session held 2026-08-25 which established that nothing in `src/` held, serialized or modulated non-APVTS state at all, and that this single gap blocked four separate parts of the settled OvertoneGenerator design. The developer's decision was to build the layer immediately rather than ship the oscillator output module volume-only: *"we are going to need it and it will only get more expensive to implement later."*

**The stride is the one part of this design that came from the developer pushing back**, and it is worth recording why, because the recommendation it overturned was defensible. The recommendation was float storage plus a `Kind`, with no stride — which makes a breakpoint curve *four* entries (position, value, tension, count) that must agree about their length, an invariant nothing enforces and exactly the class of bug with no compiler error and no test. The developer asked why the structured-entry option had not been recommended instead. Answering that honestly surfaced that the objection to structs was **concurrency, not shape**: a three-float breakpoint is 12 bytes, `std::atomic` of that is not lock-free on MSVC, so it falls back to a mutex and cannot be read on the audio thread at all. The stride resolves both sides — a curve is *one* entry of N points with *one* count that cannot desync, while storage stays plain atomic floats.

**The chapter order and the type locations both changed before implementation started.** The plan ordered this file first and the layout second; that could not be executed, because this constructor builds from that layout and these tests need real entries with real defaults. The developer chose swapping the two over folding them into one commit or decoupling the registry from its layout. `Kind` and `DefaultGenerator` moved to the layout file in the same decision, since the layout builder has to name both to state a declaration — this class aliases them back in, so a caller still spells them `DomainStateRegistry::Kind`.

**Serialization arrived the next day, 2026-08-26**, along with the processor wiring that calls it. Its one correction to the original design: an earlier version of the plan had the processor attaching the domain-state node by mutating `apvts.state` in place, which would have been a data race — `getStateInformation` may be called from a thread that is neither the audio nor the message thread, which is why `copyState()` exists at all. The tree is copied first and augmented second.

**Its first two real consumers arrived 2026-08-27**, both for the output module's mute and polarity: `OutputSectionComponent` writes through `set()` and polls the version counters through the watcher, and `OvertoneEngine` resolves the same two handles once and reads them per block. That is the first time the write choke point, the handle rule and the polling convention have all been exercised by shipping code rather than by tests.

**The polling watcher that reads these version counters arrived 2026-08-27**, as [`DomainStateWatcher`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md) — the last source file of the layer. Nothing registers with it yet, since no UI control reads domain state.

**The active count got a declared default on 2026-09-06**, when the first variable-length entry
arrived: the remap insert's per-block curve. Until then `resetToDefault()` had nothing else to restore
a count from, so it restored the *element count* -- correct for every entry that existed and wrong for
a curve, which would have come back from a reset with sixteen live points rather than the two it
starts life with. `EntryDeclaration::defaultActiveCount` is negative by default and means "all of
them", so no declaration written before this changed behaviour. The bug it prevents is the quiet kind
this layer keeps producing: nothing throws, nothing fails to compile, and the user simply finds
handles they never drew.

**Still deliberately absent, each for a stated reason:** undo (the shape permits it, nothing records a transaction), and any modulation write path (a router running at audio rate must not write base values at all, so `set()` is not intended to become real-time safe).

### 2026-09-11 — Every entry states which component it belongs to

`EntryDeclaration` gained a `scope` as its **first** member, which is the enforcement and not a
stylistic choice: aggregate initialisation lets trailing members be omitted, so a scope at the end
would silently default on a declaration that forgot it, and a forgotten scope is invisible — the
entry simply stops being reset by its own component's Init.

`resetScopeToDefault()` restores exactly what `resetAllToDefault()` would for the entries it covers,
values **and** active counts. That second half is not a detail: a curve declares sixteen elements and
two live points, so a reset restoring only values leaves a curve with sixteen live points where a
fresh one has two.

Why a scope exists at all is in [`docs/human-documentation/src/Core/Parameters/ParameterScope.md`](docs/human-documentation/src/Core/Parameters/ParameterScope.md).

## Open questions / friction with Plugin-vision

- **The eight-slot pre-allocation is not reflected here**, because it is not reflected in the layout this reads. Both files become slot-aware in one coordinated change or neither does.
- **Nothing yet reads a `Kind`.** It is stored and returned faithfully, but the façade that would interpret it — turning a `Bool` into a toggle and an `Enum` into a choice list for the typed-input popup — does not exist, because the popup is still hard-typed to `juce::RangedAudioParameter*`. Until that refactor lands, right-clicking a domain-state control does nothing.
- **`LoadResult` is returned and dropped.** `setStateInformation()` ignores it, because nothing yet decides what a partial load should *do* — warn, refuse, or load anyway. It is information that exists rather than information that is used.
- **Nothing reads a `Kind` still**, mute and polarity included. Both are `Kind::Bool` and both consumers hard-code a `>= 0.5f` threshold of their own rather than asking the registry what the value means.
- **`getActiveCount()` got its first real writer on 2026-09-06** -- [`RemapCurve`](docs/human-documentation/src/Core/Curve/DrawableCurve.md), which is also the layout's first strided *and* variable-length entry, and therefore the first thing to exercise the shape decision this class was built around. The mechanism shipped proven-but-unused for eleven days, which was intended rather than overlooked: adding it later would have meant revisiting every entry.

## Reference

**Public types:**
- `Kind` — alias of `DomainStateConfigs::Kind`.
- `DefaultGenerator` — alias of `DomainStateConfigs::DefaultGenerator`.
- `EntryDeclaration` — alias of `DomainStateConfigs::EntryDeclaration`.
- `Handle` — opaque entry reference. `Handle()` default-constructs invalid; `isValid()`; defaulted `operator==`; private `Handle(int)` and `int index = -1`, with the registry as a friend.

**Construction:**
- `DomainStateRegistry()` — builds the shipping layout. Allocates; message thread.
- `DomainStateRegistry(std::vector<EntryDeclaration>)` — builds a caller-supplied layout. The test seam.

**Resolution:**
- `resolve(const juce::String&)` — ID to handle, or an invalid handle. Message thread only; does **not** allocate when handed a shared ID constant — it is kept off the audio path for its hash-and-compare cost.

**Reads** (any thread including audio, allocation-free, benign on an invalid handle or out-of-range index):
- `get(Handle, int element, int lane = 0)` — one value in plain units; `0.0f` when unaddressable.
- `getElementCount(Handle)` / `getStride(Handle)` — the entry's shape; `0` when invalid.
- `getKind(Handle)` — `Kind::Float` when invalid.
- `getRange(Handle)` — the clamp range; an empty range when invalid.
- `getActiveCount(Handle)` — how many elements are currently meaningful.
- `getVersion(Handle)` — the change counter. Acquire load; compare for inequality only.

**Writes** (message thread only, none real-time safe):
- `set(Handle, int element, float plainValue, int lane = 0)` — the single write path. Clamps to range, bumps the version once.
- `setActiveCount(Handle, int)` — clamped to `0 .. elementCount`; bumps the version; touches no value.
- `resetToDefault(Handle)` — copies the materialised defaults back, restores the active count, bumps the version once.
- `resetAllToDefault()` — the above for every entry.

**Serialization** (message thread only; a pure transformation of a tree the caller owns):
- `struct LoadResult` — `entriesRestored`, `entriesDefaulted`, `entriesMalformed`, and `ok()` (no entry was malformed). The three counts always sum to the number of declared entries.
- `writeInto(juce::ValueTree&)` — replaces any existing domain-state child with the current values, stamping the layout version. Scalars as text, everything else as a packed blob plus counts.
- `readFrom(const juce::ValueTree&)` — restores per the tolerance rules, matching entries by ID, and returns what happened. An absent domain-state node resets everything.

**Private:**
- `struct Entry` — `id`, `kind`, `elementCount`, `stride`, `rangeMin`, `rangeMax`, `values` (atomic floats), `defaults` (plain floats), `activeCount`, `version`. Neither copyable nor movable.
- `build(const std::vector<EntryDeclaration>&)` — the shared constructor body; clamps shapes, materialises defaults, fills the ID map.
- `entryFor(Handle)` — the entry a handle names, or `nullptr`. The single bounds check every accessor funnels through.
- `readEntry(Handle, const juce::ValueTree&, LoadResult&)` — restores one entry and counts the outcome. Split out of `readFrom()` so the tolerance rules read as early returns rather than as nesting.
- `entries` — `std::vector<std::unique_ptr<Entry>>`; handles index into it.
- `idToIndex` — `std::unordered_map<juce::String, int>`; the only thing that touches strings after construction.

- `resetScopeToDefault(scope)` — `resetToDefault()` for every entry in one scope, each bumping its
  own version. The filtered form of `resetAllToDefault()`.
- `Entry::scope` — private; copied from the declaration at construction and compared for equality by
  the reset walk, so no index is ever derived from an enumerator's value.

## Counts as an edit (2026-10-24)

- 2026-10-24: each entry carries `countsAsEdit` from its declaration, so the preset modified check can skip view state the developer wants saved but never counted as an edit.

## Source files

**Documents this file:**
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Core/Parameters/DomainStateRegistry.cpp`](src/Core/Parameters/DomainStateRegistry.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Tests/UnitTests/DomainStateRegistryTests.cpp`](src/Tests/UnitTests/DomainStateRegistryTests.cpp)
- [`src/Tests/UnitTests/DomainStateSerializationTests.cpp`](src/Tests/UnitTests/DomainStateSerializationTests.cpp)
- [`src/Core/Parameters/DomainStateWatcher.h`](src/Core/Parameters/DomainStateWatcher.h)
- [`src/Core/Serialization/PresetSerializer.h`](src/Core/Serialization/PresetSerializer.h)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)

- 2026-10-23: serialization can be restricted to a list of handles, so a component preset reads and writes only the entries its scope owns.
