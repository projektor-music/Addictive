# HarmonicChainState

## Related docs
- [`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md) — the two entries this class reads and writes
- [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md) — the forty block parameters it resets
- [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md) — the storage and handle model
- [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) — the other reader of the same two entries
- [`docs/conventions.md`](docs/conventions.md) — the block-identity-versus-position rule
- [`docs/glossary.md#parameter-block-harmonic-inserts`](docs/glossary.md#parameter-block-harmonic-inserts)

## Role
Owns the harmonic chain's topology — which effect occupies each insert block, what order the blocks are
processed in, and which of each block's three targets are engaged — and is the only place the
block/position split is implemented.

## Design reasoning

**It exists because the split has to have exactly one implementation.** A block is an identity that
owns eight parameters; a position is where that block currently sits in the processing order.
Placing, removing and reordering each touch a different combination of the two registries, and
getting any of those combinations wrong is invisible — the sound is right, the faces are right, and a
producer discovers months later that their automation drives the wrong effect. Three UI call sites
reaching into two registries directly is how that happens; one class is cheap insurance against it.

**Reordering writes only the order array.** `moveBlockToPosition()` reads the five block indices out,
rotates them in plain memory, and writes them back. Nothing else in the plugin is touched, and the
unit suite asserts that by snapshotting *every* host parameter across a reorder — not just this
chain's forty, because a reorder that reached anything at all is a reorder that could have reached
automation.

**A rotation rather than a swap.** A drag reads as "put this here and let the rest close up". A swap
would fling whatever occupied the target position across the bar to where the dragged slot came from,
which is not what the pointer said.

**The order is rebuilt in a local array rather than rotated in place through the registry.** Rotating
through the registry would publish a half-moved order to anything reading it between writes, and the
array is five elements long — there is nothing to gain by being clever with it.

**Removing an effect resets every parameter that block owned, and this is a developer decision rather
than an implementation convenience.** In their words, 2026-09-05: *"the depth knobs are part of the
effect, so they die with the now removed effect, otherwise we would have a depth of nothing being
applied which makes no sense."* The same reasoning extends to the five generic parameters, which
describe controls belonging to an effect that is no longer there.

**The rejected alternative was leaving the depths for re-placement**, so that removing and re-adding
the same effect type restored its settings. That has a real argument behind it — it is exactly what
the slot face's target toggles do across an off→on — but the two cases differ in the way that
matters: with a toggle the effect is still there, and after a removal it is not. The accepted cost is
that there is no undo, so an accidental removal loses the settings.

**The reset goes through each parameter's own declared default rather than through a literal zero**,
so the reset value and the declared default cannot drift apart. The three target toggles are reset
alongside the parameters, back to engaged: a block that has never held anything reads as fully
engaged, so one that has just been emptied must too — otherwise the next effect placed there ignores a
depth for a reason nothing on screen explains.

**The target toggles are a strided entry, three lanes per block, rather than three entries.** The three
are one control group: a face redraws all three together, and a version counter per target would tell
it three times that its own row changed. They default to engaged, because a freshly placed effect is
already inert (its depths are zero) and defaulting the toggles off as well would mean raising a depth
did nothing until a second control was found and switched — which reads as a broken control rather
than as a safety.

**A disengaged target's depth reaches the engine as exactly zero while its parameter keeps its value.**
That survival is the entire argument for a toggle over "just set the depth to 0", and it is asserted
directly rather than inferred.

**Placing does not touch the order list.** A newly filled block keeps whatever position it already
had, because placing an effect is not a reordering gesture. Placing also does not reset the block's
parameters: they are already at their defaults if the block was empty, and a placement over a live
effect is the caller's decision to make loudly rather than this class's to clean up quietly.

**Out-of-range indices are ignored rather than clamped or asserted.** A UI reaching in with a stale
index during a rebuild should do nothing — clamping would silently rewrite block 0 instead.
`getBlockAtPosition()` answers an out-of-range position with the position itself, which is what the
identity permutation would have held, so a stale index reads as "unmoved" rather than as garbage.

**Message thread only, and the engine deliberately does not use it.** Every mutator writes a host
parameter or a domain-state entry, and `setValueNotifyingHost()` is not safe from the audio thread.
The engine reads the same two entries directly through its own handles, so nothing about this class
sits between the audio thread and its data.

**The permutation invariant is not enforced at the storage layer.** The registry stores five clamped
floats and has no notion that they must be distinct, so a duplicated block index would process one
effect twice and silently drop another. Only the code writing the array preserves the property, and
only the unit suite checks it.

## History & evolution

**Created 2026-09-05**, in the first chapter of the second of four sequenced plans from that day's
lower-bar grilling session. It has no prior form.

The one design decision with a discarded predecessor is the block/position split itself, and the
predecessor was never built: the planning session's own assumption was that a slot's parameters
belong to the slot. The developer corrected that during the grilling session, on the grounds that
reordering would then re-point every automation lane. What exists here is the corrected version, and
the correction is recorded rather than the assumption being quietly dropped, because the simpler
wrong version is what a future session will propose again.

**This class was not in its plan's "Files to be touched" table.** The chapter was written as
declarations plus tests, but its own test list requires place, remove and reorder operations that
touch both registries — writing them inside the test file would have tested nothing real. The plan's
Known issues records the addition.

## Open questions / friction with Plugin-vision

- **Nothing reads the two entries yet.** The engine's chain walk, the slot face and the drag all
  arrive in later chapters of the same plan; until then this class is written and tested against no
  consumer.
- **`§4.3`'s modular patcher will face the same block-versus-position question** on a larger and
  unbounded canvas, where a fixed pre-allocated grid is not available. The rule generalises; the
  fixed five-block implementation does not.

## Reference

- `slotCount` — how many insert blocks the chain has, occupied or not. Five.
- `emptyOccupant` — the occupant value meaning nothing is placed. Zero, never a valid effect type.
- `HarmonicChainState(DomainStateRegistry&, ParameterRegistry&)` — resolves and caches the two handles.
- `targetCount` — how many targets a block has. Three.
- `Target` — `Volume` / `Phase` / `Ratio`, as lanes into the strided target-enable entry.
- `getOccupant(int block)` — which effect type occupies a block, or `emptyOccupant`.
- `place(int block, int insertType)` — writes the occupant; touches nothing else.
- `remove(int block)` — clears the occupant, resets all eight of that block's parameters, and
  re-engages its three targets.
- `isTargetEnabled(int block, Target)` — whether a target is engaged. True for an out-of-range block.
- `setTargetEnabled(int block, Target, bool)` — engages or disengages one target.
- `getBlockAtPosition(int position)` — which block is processed at a position.
- `getPositionOfBlock(int block)` — where a block currently sits in processing order.
- `moveBlockToPosition(int block, int position)` — rotates the order array; writes no parameter.
- `isInRange(int index)` — private; whether an index addresses a real block or position.
- `resetParameterToDefault(const juce::String&)` — private; resets one parameter to its declared default.
- `domainState`, `parameters` — private references to the two registries.
- `occupantHandle`, `orderHandle`, `targetEnableHandle` — private handles resolved once at
  construction.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Inserts/HarmonicChainState.h`](src/Generate/Overtone/Inserts/HarmonicChainState.h)
- [`src/Generate/Overtone/Inserts/HarmonicChainState.cpp`](src/Generate/Overtone/Inserts/HarmonicChainState.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Tests/UnitTests/EffectsStripStateTests.cpp`](src/Tests/UnitTests/EffectsStripStateTests.cpp)

**Phase Cycles toggle (2026-10-29).** Each block carries a Phase Cycles flag, off by default and written off again on place() and remove(), so a newly placed effect never inherits its predecessor's choice.

## Bypass (2026-11-01)

A bypass is block state, so it follows a reorder, and a removal clears it.
