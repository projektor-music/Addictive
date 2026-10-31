# ModulationRouter.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md).
- What it drives: [`docs/human-documentation/src/Modulation/ModulationSource.md`](docs/human-documentation/src/Modulation/ModulationSource.md).
- What it hands consumers: [`docs/human-documentation/src/Modulation/ModulatedRead.md`](docs/human-documentation/src/Modulation/ModulatedRead.md).
- The numbering it resolves: [`docs/human-documentation/src/Modulation/ModulationTargets.md`](docs/human-documentation/src/Modulation/ModulationTargets.md).
- Where assignments live: [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md).

## Role
The one thing that reads assignments, drives sources and resolves values. Everything else in the
modulation system is either something it drives or something that reads what it produced.

## Design reasoning

**Modulation resolves at read and is never written back.** No parameter and no domain-state entry ever
holds a modulated value: the base stays exactly where the user put it, and a consumer that wants the
modulated number asks for it. That is what makes a modulated control still show what was dialled in,
what makes removing an assignment restore the sound with nothing to undo, and what stops a modulated
value being saved into a preset as though a user had chosen it. The rejected alternative — writing the
resolved value back into the parameter each block — is how the value and the control drift apart, and
it makes a host recording automation record the modulation as well as the gesture.

**Every value moves on a fixed chunk grid, not on the host's block.** Sources advance
`Constants::modulationChunkSamples` at a time from a counter the render owns, so one preset renders
bit-identically at any buffer size. That is not a nicety: a null-test baseline recorded at one block size
would otherwise be true only at that block size, which makes the whole audio regression suite worthless
for anything modulated. The chunk can be set to 1 for genuinely sample-accurate modulation — nothing here
assumes a chunk longer than one sample, so lowering it changes cost and not behaviour.

**The block's transport is carried forward per chunk, not left where the host reported it.** A host
reports one bar position per block and a timeline-locked phase is read per chunk, so `advanceChunk()`
moves `ppqPosition` and `samplesElapsed` on by the chunk it just advanced. Without it every chunk of a
block was advanced with the same position, and a transport-locked LFO stepped once per buffer instead of
sweeping. `beginBlock()` overwrites both with the host's own numbers every block, so the carry never
accumulates drift and a relocated playhead stays authoritative. The rejected alternative — having each
source interpolate the position itself — would have put the same arithmetic in every modulator that ever
locks to the timeline.

**A target's row is `maxVoices + 1` wide, and the extra column is the voiceless read.** A consumer with
no voice of its own — the harmonic cook, a UI marker — reads the last-triggered voice's value. On a chord
that is one voice's envelope standing in for all of them, which is wrong; it is wrong in exactly the way
a single shared harmonic spectrum is already wrong, so it is the same compromise rather than a new one.
Fixing it means per-voice spectra, which is a different and much larger decision.

**Accumulation happens in normalised space, and the clamp happens once.** Each driven row is seeded with
its base converted to 0..1, every assignment adds `depth * shaped` to it, and only then is the sum clamped
and mapped back through the target's own range. Clamping per assignment was rejected because it makes two
half-depth modulators reach somewhere a single full-depth one cannot — the arithmetic would depend on how
a user happened to split the depth.

**Unipolar and bipolar differ in one expression and nowhere else.** `shaped` is the source value, or
`value * 2 - 1` when bipolar. Everything downstream is identical, which is what stops the two modes
acquiring separate behaviour.

**A discrete target is quantised on read.** A `Bool`, `Int` or `Enum` domain-state target has no meaning
between its steps, so the resolved value is rounded rather than left to whatever the consumer's own cast
does. A boolean is therefore a two-step enum whose boundary sits at exactly 0.5, not a special case.

**The tables a `ModulatedRead` points into are allocated in the constructor, not in `prepare()`.** Their
sizes come from the binding table, which is complete and immutable once the constructor returns. Allocating
them in `prepare()` — which the plan originally specified — would leave a consumer that had already
resolved holding freed memory after the first resize.

**A domain-state target's base is a const pointer straight at the entry, the same shape a parameter
target's is.** A per-block mirror was tried first, on the reasoning that `DomainStateRegistry` keeps its
storage private and a read pointer would be the first hole in that. It was wrong twice over: the mirror
was one block stale, and a consumer that never calls `beginBlock()` — a unit case rendering the engine
alone — would never see it refreshed at all. `DomainStateRegistry::getRawPointer()` hands out a **const**
pointer, so the single-write-path invariant that privacy protects is untouched; what a caller gains is
the right to skip a bounds check it has already done once.

**The assignment list is double-buffered and version-gated.** `beginBlock()` compares the entry's version
counter and re-reads only when it has moved, into the spare buffer, then flips. The per-target assignment
counts and the driven-target list are rebuilt in that same pass rather than per chunk, because both change
only when the list does — and the count is what every consumer's read branches on, so recomputing it per
chunk would be work nothing could observe. A row is therefore *seeded* each chunk rather than zeroed, and
nothing has to clear a row that stopped being driven: a row is only read while its count is above zero, and
that count went to zero in the same rebuild that dropped it.

**The write order on the message thread is what keeps the audio thread's read whole.** `assign()` writes
its five lanes and sets the active count *last*, so a new assignment becomes visible whole or not at all.
`removeAssignment()` drops the count *first*, so the audio thread never walks a list mid-shuffle — only a
shorter one it has already seen. A mutex was not available: `beginBlock()` runs on the audio thread.

**An unbound target is not an error.** A target whose owner does not exist yet — every `Lfo1_*` until the
LFO lands — is simply not routable, and `readFor()` answers an unresolved read that reads as zero. Throwing
is reserved for a target that names a parameter or entry that *should* exist and does not, which turns
deleting a parameter out from under a target into a startup failure rather than a modulation that silently
does nothing.

### A bipolar source reads -0.5 .. +0.5, not -1 .. +1

The shaping was `value * 2 - 1`, which spans 2 where a unipolar assignment spans 1 — so a bipolar
depth of one half already filled the target's whole range and the top half of the depth control did
nothing that the bottom half had not already done. It is now `value - 0.5f`, so full depth fills the
whole range in either polarity and half depth covers exactly half of it, the same relationship
unipolar has always had.

**Why the depth was not halved at the assignment site instead.** The depth is the number the user
dialled in and the number the per-parameter popup shows, so halving it there would have made the
stored value and the displayed value disagree — the fix belongs where the polarity is already the
only difference between the two branches.

The unipolar and bipolar paths still differ in exactly one expression, which is what made this a
one-line change at two sites rather than a rework.

## History & evolution

**Created 2026-09-13**, landing headless with no consumer and no pixel depending on it — deliberately, as
the last point at which a wrong substrate is cheap to replace. Its unit suite was written in the same
session and before anything else touched it.

**Wired up later the same day**, when `OvertoneEngine` stopped reading parameters directly. That is what
replaced the per-block mirror with a direct read pointer, and what put `advanceChunk()` inside the
engine's sample loop.

## Open questions / friction with Plugin-vision

- **The voiceless collapse is a stated compromise, not a solved problem.** A chord's harmonic cook reads
  one voice's modulation. It matches the existing single-spectrum limitation and will need revisiting at
  the same time that does.
- **The engine drives the chunk grid, not the processor.** `beginBlock()` is the processor's, once per
  block; `advanceChunk()` is called from `OvertoneEngine`'s sample loop, because the processor would have
  to slice the MIDI buffer per chunk to do it — which allocates, and is unworkable at a chunk size of one.
  **The call moves above the engine the moment a second renderer exists**, and nothing enforces that but
  this sentence. A consumer that drives the engine without the processor — a unit case — has to call
  `beginBlock()` itself, or an assignment never reaches the audio side.
- **Assignment depth is not automatable.** The vision says a producer wants to automate depth; it lives in
  a domain-state lane today, reachable by a modulator but not by a host.
- **A torn read is possible but bounded.** A depth adjusted while the audio thread is re-reading can be
  seen mid-write for one block. Both other operations are ordered against the active count; this one is a
  single float lane and is left as is.

## Reference

**Construction:**
- `ModulationRouter(ParameterRegistry&, DomainStateRegistry&)` — resolves the assignment entry, binds every
  target that has an owner, sizes every table, and seeds the published values. Throws `std::runtime_error`
  naming the target when a binding's parameter or entry is missing.

**Message thread:**
- `prepare(double sampleRate)` — clears every row, prepares every registered source, forces the next
  `beginBlock()` to rebuild.
- `addSource(ModulationSourceId, ModulationSource&)` — registers a source in the slot its id indexes.
- `assign(source, target, depth, bipolar)` — adds, or adjusts the existing pair. Returns the index, or −1
  at the cap.
- `removeAssignment(int index)` — removes and closes the gap, keeping the live ones a prefix.
- `findAssignment(source, target)` — the index, or −1.
- `getAssignmentCount()` — how many are live.
- `getBoundTargets()` — every target actually resolved, in binding order, since the enum cannot be walked.

**Audio thread:**
- `beginBlock(const ModulationContext&)` — caches the transport, refreshes the domain-state mirror, and
  re-reads the assignment list when its version has moved.
- `advanceChunk(int samples)` — advances every source and the block's transport, then seeds, accumulates,
  clamps, maps back, quantises, copies the voiceless column and publishes.
- `noteOn(int voice)` / `noteOff(int voice)` — forwarded to every source; `noteOn` also records the voice
  the voiceless column copies.
- `readFor(ModTarget)` — the cached route, held by the consumer forever.

**Either thread:**
- `publishedValue(ModTarget)` — the last resolved voiceless value, or the base while nothing drives it.

**Private:**
- `voicelessIndex` (public) — `Constants::maxVoices`, the last column of a row.
- `rowWidth` — `maxVoices + 1`.
- `TargetBinding` — `base`, `entry`, `range`, `kind`, `isDomainState`.
- `Assignment` — `source`, `target`, `depth`, `bipolar`, `enabled`.
- `bindingIndexForTarget` — the offset table, a target number indexing its binding index or −1.
- `resolved`, `assignmentCounts`, `published`, `drivenBindings`.
- `assignmentBuffers`, `assignmentCountsPerBuffer`, `liveBuffer`, `assignmentVersion`,
  `hasReadAssignments`.
- `sources`, `context`, `sampleRate`, `lastTriggeredVoice`.

## Source files

**Documents this file:**
- [`src/Modulation/ModulationRouter.h`](src/Modulation/ModulationRouter.h)
- [`src/Modulation/ModulationRouter.cpp`](src/Modulation/ModulationRouter.cpp)

**Related — source for files this doc refers to:**
- [`src/Modulation/ModulationTargets.h`](src/Modulation/ModulationTargets.h)
- [`src/Modulation/ModulationSource.h`](src/Modulation/ModulationSource.h)
- [`src/Modulation/ModulatedRead.h`](src/Modulation/ModulatedRead.h)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Tests/UnitTests/ModulationRouterTests.cpp`](src/Tests/UnitTests/ModulationRouterTests.cpp)

## noteOnContinuing() (2026-10-03)

Forwards a legato note-on to every source and records the voice as the last triggered, like `noteOn()`.

## Mod Matrix strips (2026-10-24)

2026-10-24: the router keeps a strip per modulated target, scales every depth by its amount and mutes it when bypassed, as the developer settled for the Mod Matrix tab, and lists strips grouped by their earliest modulator in bar order, as the developer chose over signal-chain order.

## Amount targets (2026-10-24)

2026-10-24: amount targets resolve in a first pass and scale their strip's depths per voice, because the developer made the strip amount modulatable against the recommended plain value.

**Copies of one pair (2026-10-29).** `addAssignment()` appends a copy even when the pair exists while `assign()` keeps editing the first, removing a copy renumbers the later copies' depth modulation down by one so nothing drives the wrong copy, and the audio thread counts each assignment's occurrence on refresh to find its depth binding.

**2026-10-31:** Bindings cover every generator, so a generator is reachable before it is held and its slot never changes the table.
