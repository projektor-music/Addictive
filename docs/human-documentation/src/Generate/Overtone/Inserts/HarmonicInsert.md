# HarmonicInsert

## Related docs
- [`docs/human-documentation/src/Generate/Overtone/Inserts/_module.md`](docs/human-documentation/src/Generate/Overtone/Inserts/_module.md) — the folder's shared reasoning
- [`docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsertType.md`](docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsertType.md) — which effects implement it
- [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) — the only caller of `apply()`
- [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md) — where depths and generic parameters come from

## Role
The interface every harmonic effect implements, plus the small value types the chain hands it: what an
effect can reach, how much of it is reaching, and the arrays it transforms.

## Design reasoning

**The interface is the narrowest thing that can still be an effect** — see
[`docs/human-documentation/src/Generate/Overtone/Inserts/_module.md`](docs/human-documentation/src/Generate/Overtone/Inserts/_module.md)
for why, since the same argument covers the whole folder. What is specific to this file is the shape
of the four value types around it.

**`InsertTargets` is three named booleans rather than a bitmask.** There are exactly three targets,
they are not a set that grows, and every consumer asks about one of them by name — the slot face greys
one column, the tests assert one target. A mask would buy nothing but bit arithmetic at each of those
call sites. It is part of the *interface* rather than something the face guesses, because only the
effect knows which targets it can meaningfully act on.

**`supportedTargets()` is fixed for an effect's lifetime.** The face reads it once when the effect is
placed and greys the columns it excludes, so a value that changed afterwards would leave a live
control drawn as dead. Stated as a contract because nothing enforces it.

**`InsertDepths` carries 0..1 fractions, not the 0..100 percentages the parameters hold.** The
conversion happens once, at the engine's parameter boundary, which is the same
convert-at-the-boundary rule the locked slot's degrees follow. An effect never sees a producer's unit
and so cannot divide by 100 in the wrong place.

**`areAllZero()` lives on the depths rather than in the walk**, so the skip rule reads as a property
of the value rather than as three comparisons the walk happens to make.

**`CookedArrays` holds references, not pointers or copies.** References so an insert cannot be handed
null; in place rather than in-and-out so a chain of effects needs no intermediate buffers on the audio
thread. The arrays hold the drawn values when the chain starts and the finished values when it ends,
which means an effect sees whatever the effects before it left behind — the reason an effect must
never assume the harmonic series it was designed against.

**`InsertSlot` is what the walk iterates, and an empty block is a null pointer in it.** That keeps the
walk a plain pass over five slots rather than a search for the occupied ones.

**`apply()` is `const` and `noexcept`.** Const because an effect's own configuration arrives as
arguments and never as mutable state, which is what lets one instance serve every cook; `noexcept`
because it runs on the audio thread and there is nowhere for an exception to go.

**Zero-depth neutrality is explicitly NOT this interface's responsibility**, and the doc comment says
so in the deliberately-not-handled position. The walk skips a block whose depths are all zero, so an
effect cannot get its own no-op wrong. It still decides what a *partial* depth means, which is the
half no shared rule can cover.

## History & evolution

**Created 2026-09-05**, in the chapter that added the abstraction and the engine's chain walk. It has
no prior form.

**The planning session sketched `supportedTargets()` returning a `TargetMask`.** That name was kept in
the plan and dropped in the code for the reason above — three flags, three by-name consumers, no
growth. Recorded rather than silently changed, because "mask" is what the plan's reader will look for.

**`parameterNames()` was in the sketch and is implemented with no consumer**, deliberately. The effect
is the only thing that can say what its five anonymous 0..1 values mean, and the floating editor that
will ask for those names is a separate plan; leaving the method out would have meant the interface
changing under the first effect that needed it.

## Open questions / friction with Plugin-vision

- **No effect implements this yet outside the tests.** The remap insert is the one that ships.
- **`parameterNames()` allocates**, so it is message-thread only — fine for an editor, and a
  constraint worth remembering if anything ever wants a parameter name from the audio thread.

## Reference

`InsertTargets`
- `volume`, `phase`, `ratio` — whether the effect can reach each of the three harmonic arrays.

`InsertDepths`
- `volume`, `phase`, `ratio` — how much of the effect reaches each target, each 0..1.
- `areAllZero()` — true when no target is being driven, which is what makes the block skippable.

`InsertParams`
- `values` — the block's five generic parameter values, in declaration order, each 0..1.

`CookedArrays`
- `volumes`, `phases`, `ratios` — references to the three harmonic arrays, transformed in place.

`InsertSlot`
- `insert` — the live effect, or nullptr for an empty block.
- `depths`, `params` — that block's settings.

`HarmonicInsert`
- `~HarmonicInsert()` — virtual; the engine owns every insert through a base-class pointer.
- `supportedTargets()` — which targets this effect can reach; fixed for its lifetime.
- `parameterNames()` — display names for the generic parameters it uses. Allocates; message thread.
- `apply()` — transforms the arrays in place. Audio thread; allocation-free.
- `HarmonicInsert()` — protected; only ever constructed as the base of a concrete effect.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Inserts/HarmonicInsert.h`](src/Generate/Overtone/Inserts/HarmonicInsert.h) *(header-only; no `.cpp`)*

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Inserts/HarmonicInsertType.h`](src/Generate/Overtone/Inserts/HarmonicInsertType.h)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/Tests/UnitTests/StubHarmonicInsert.h`](src/Tests/UnitTests/StubHarmonicInsert.h)
