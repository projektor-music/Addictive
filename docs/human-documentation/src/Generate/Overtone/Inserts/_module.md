# Inserts/ — the harmonic effect chain

## Related docs
- [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) — the cook this folder plugs into
- [`docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicChainState.md`](docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicChainState.md) — the topology half
- [`docs/human-documentation/src/Generate/Overtone/Inserts/InsertLibrary.md`](docs/human-documentation/src/Generate/Overtone/Inserts/InsertLibrary.md) — what the UI may know about a type
- [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md) — the five blocks' forty parameters
- [`docs/conventions.md`](docs/conventions.md) — "A parameter belongs to an identity, never to a position"
- [`docs/glossary.md#parameter-block-harmonic-inserts`](docs/glossary.md#parameter-block-harmonic-inserts)

## Role
Everything the OvertoneGenerator's harmonic effect chain is made of: what an effect *is*, what
effects exist, and which one sits in which slot in what order.

## Design reasoning

**The folder splits along one line: topology versus transform.** `HarmonicChainState` says *what is
where* and is message-thread only. `HarmonicInsert` says *what an effect does* and runs on the audio
thread. Nothing crosses: the engine reads the topology through its own domain-state handles rather
than through the state class, so no message-thread object sits between the audio thread and its data.

**An insert is deliberately the narrowest thing that can still be an effect.** It receives the three
harmonic arrays, its own depths and its own five parameter values, and transforms the arrays in
place. It reads no parameter, resolves no handle, does not know which block it occupies and does not
know what runs before or after it. Everything it cannot see is something it cannot get wrong, and all
of it is the chain walk's business instead.

**Metadata is a property of the TYPE, not of an instance**, and that split is what makes the slot face
possible at all. The engine owns every insert instance privately and runs it on the audio thread, so a
face that had to ask an instance what it supports could not be written. Name, targets, whether there
is an expanded editor, and what the generic parameters are called therefore live in
`InsertDescription`, reached through an `InsertLibrary`. `HarmonicInsert` itself carries only
`apply()`.

**A slot depends on "a library", never on "the library".** `InsertLibrary` is an interface with a
shipping implementation, and it looks like indirection for its own sake until you notice that the
shipping library is empty: a face written against it directly could never be shown occupied, so the
toggles, the greying, the remove button and the picker's own rendering would all go unverified until
the remap arrives. It is better layering independently of that.

**The three target toggles are per-block domain state, strided three lanes wide.** A disengaged
target's depth reaches the chain as exactly zero while its parameter keeps the value the user set --
which is the entire argument for a toggle over "just set the depth to 0", since the value survives the
A/B. They default to engaged: a freshly placed effect is already inert because its depths are zero, so
defaulting the toggles off as well would mean raising a depth did nothing until a second control was
found and switched.

**Neutrality at zero depth belongs to the walk, not to the effect.** A block whose three depths are
all zero is skipped outright, so an effect never implements its own no-op case. Two things follow that
are worth stating: placing an effect cannot change the sound until a depth is raised — which is what
keeps every recorded null baseline valid — and a bug in one effect's zero handling is a bug that
cannot exist.

**The chain is walked by POSITION, reading which block sits there.** Walking the blocks instead and
asking where each one sits gives the same answer only while the order list is a permutation, and it
is a permutation only because the code that writes it keeps it one. A preset written by another build
is not obliged to respect that, so an order entry naming no real block is skipped rather than indexed.

**The locked slot runs last, after every insert.** This is signal order rather than an implementation
detail: two of its controls are per-note, so drawing it first would claim randomization happens before
the inserts, and a phase remap would appear to reshape already-randomized phases. The accepted cost is
that harmonic count truncates after everything, so a curve drawn over the harmonic axis spans the full
axis even when few partials survive.

**Effect instances are constructed once and only ever selected.** The engine builds one instance of
every library type for every block in its constructor; the occupant value picks which is live. Placing
or removing an effect therefore never constructs, destroys or transfers ownership of anything while
the cook might be running — an effect's lifetime is kept out of the audio thread entirely rather than
made safe on it. One instance per block rather than one shared across blocks, because an effect may
hold per-instance state later and two blocks running the same type must not share it.

**Five generic parameters per block, mapped by the effect.** The APVTS entry cannot say what a value
means, because that depends on which effect occupies the block and the parameter list is fixed at
instantiation. So the block declares five anonymous 0..1 values and the effect TYPE declares what they
are, through `InsertDescription::parameterNames`.

**Depths and phase arrive already converted.** A depth is a 0..100 percentage to a producer and a
0..1 fraction to an effect; the conversion happens once, at the engine's parameter boundary, exactly
as the locked slot's degrees become a cycle fraction there. An effect never sees a producer's unit.

## History & evolution

**Created 2026-09-05**, from the lower-bar grilling session of the same day. Two chapters built it:
the topology and its parameters first, then the abstraction and the engine's chain walk.

**The chain walk is a pure static on the engine rather than a method**, and this follows a precedent
set one plan earlier rather than being a new idea. The cooked arrays are private and nothing reports
them, so the only way to assert what the chain *did* is to hand the arithmetic its inputs directly —
the same move `tunedSemitoneOffset()` and `cookedHarmonicVolume()` already made, for the same reason.
The rejected alternative was a test-only accessor onto the cooked arrays, which would have made an
intermediate stage of the chain observable from outside the engine; the engine's own doc comment
explicitly says that stage must stay private, because later work inserts more stages into it.

**The locked slot's work moved out of the copy loop.** Before the chain existed, `recookArrays()`
applied the phase offset and the harmonic-count truncation while copying the drawn values out of
domain state. The inserts now run between those two things, so the copy became a plain copy and the
locked slot became a tail. The arithmetic is unchanged — same operations, same order, same values —
which is what let all six null baselines stay bit-identical through the move.

## Open questions / friction with Plugin-vision

- **The library is empty.** The remap insert is the one effect that ships, and it is built last of the
  four sequenced plans, so everything here is exercised by a test-only stub until then. The stub is
  deliberately non-commutative, because a commuting one would let a walk that ignored the order list
  entirely pass every ordering test.
- **`InsertDescription::parameterNames` has no consumer yet.** It exists because the effect type is
  the only thing that can say what its five generic values mean, and the floating editor that will ask
  is a plan away.
- **Nothing enforces the order list's permutation invariant at the storage layer.** The walk tolerates
  a corrupt list rather than repairing it, so a duplicated entry runs one effect twice and drops
  another. That is honest but unpoliced; if a repair path is ever wanted, the walk is the wrong place
  for it.
- **`§4.3`'s patcher will need the same abstraction on an unbounded canvas**, where a fixed array of
  pre-constructed instances is not available. The narrowness of the interface generalises; the
  allocation strategy does not.

## Source files

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Inserts/HarmonicInsert.h`](src/Generate/Overtone/Inserts/HarmonicInsert.h)
- [`src/Generate/Overtone/Inserts/InsertLibrary.h`](src/Generate/Overtone/Inserts/InsertLibrary.h)
- [`src/Generate/Overtone/Inserts/HarmonicInsertType.h`](src/Generate/Overtone/Inserts/HarmonicInsertType.h)
- [`src/Generate/Overtone/Inserts/HarmonicChainState.h`](src/Generate/Overtone/Inserts/HarmonicChainState.h)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)
- [`src/Tests/UnitTests/StubHarmonicInsert.h`](src/Tests/UnitTests/StubHarmonicInsert.h)
- [`src/Tests/UnitTests/OvertoneCookTests.cpp`](src/Tests/UnitTests/OvertoneCookTests.cpp)
