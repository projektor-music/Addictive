# RemapCurve

## Related docs
- [`docs/human-documentation/src/Generate/Overtone/Inserts/_module.md`](docs/human-documentation/src/Generate/Overtone/Inserts/_module.md) — the folder's shared reasoning
- [`docs/human-documentation/src/Modulation/EnvelopeCurve.md`](docs/human-documentation/src/Modulation/EnvelopeCurve.md) — the bend function this segments a curve out of
- [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md) — where a curve actually lives

## Role
The arithmetic of a drawable curve: a handful of points on a normalised axis, a bend between each
pair, and the one function that turns a position into a value.

## Design reasoning

**Segmented, not freehand — and that choice is what makes the axis normalised.** The rejected
alternative was a 512-element array, one value per harmonic, painted directly. Three things decided
against it, and the first is the load-bearing one:

- **No resampling when the harmonic count changes.** The locked slot's count control decides how many
  harmonics are audible. A curve of points at *fractions* of the way across the axis is unaffected by
  that; a 512-point freehand array would have to be resampled every time the count moved, and a
  resampled curve is a curve the user did not draw.
- **It serializes as a handful of numbers**, not as 512 — which is the difference between an entry a
  preset can carry cheaply and one it cannot.
- **One implementation of the bend.** [`EnvelopeCurve`](docs/human-documentation/src/Modulation/EnvelopeCurve.md)'s
  stated purpose is that the painted line and the applied values call the same arithmetic. Reusing it
  extends that guarantee to the remap for free.

The thing freehand would have bought — per-harmonic detail, a comb, every other partial — is not lost,
it is simply a different effect. `docs/plugin-vision.md` §22.8 lists combs as its own candidate insert.

**This is not a transfer function, and the collision is going to mislead someone.** A remap
*modulator* (§22.6) reshapes an incoming modulation value: X is a value in, Y is a value out. A remap
*insert* is index-domain: X is a position along the harmonic axis, Y is what the harmonic at that
position receives. Same word, unrelated pairs of axes. Both the class comment and
[`docs/glossary.md`](docs/glossary.md) say so out loud for that reason.

**Graphics-free, on purpose.** The same argument
[`WaveformReconstruction`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md)
and `EnvelopeCurve` make: the editor paints `valueAt()` and the cook applies `valueAt()`, so the
picture and the sound cannot be produced by two different pieces of arithmetic. A second
implementation on either side would be a defect even on the day it was written and correct.

**Four invariants, enforced by every mutator rather than checked by the reader.** `valueAt()` runs
per harmonic on the audio thread and has *no* branch for a malformed curve — no unsorted case, no
empty case, no zero-width case beyond the one guard below. It can be written that way only because
there are always at least two points, they are sorted by x, and the first and last are pinned to
x = 0 and x = 1. A dragged point therefore clamps against its neighbours instead of passing them,
which is a UX decision that happens to also be the invariant.

**A drag clamps in x but still moves in y**, including when it is flush against a neighbour or is an
endpoint. A point that stopped answering vertically once its horizontal travel ran out reads as
having been dropped rather than as having hit a wall.

**Coincident points are allowed, and `valueAt()` guards their zero width rather than forbidding
them.** Forbidding them would mean a drag stopping a hair short of its neighbour, which is visible.
The guard returns the value on the *right* of the pair, because a zero-width segment is a vertical
step and `t` has already reached its far end.

**A new point inherits the bend of the segment it splits.** Double-clicking a line is a gesture about
future edits — adding a handle — not an edit in itself, so a curve that flattened where it was clicked
would be a surprise every time.

**`readFrom()` repairs rather than rejects.** A preset written by a build with a different maximum, or
one a user hand-edited, can claim more points than exist, leave them unsorted, or put the endpoints
anywhere at all. Every one of those loads as a *usable* curve: the count is clamped into
`[minPoints, maxPoints]`, the endpoints are repinned, and the axis is clamped non-decreasing. The
alternative — refusing the entry — would mean valueAt() needing the malformed branch this whole design
exists to avoid.

**The repair is a forward clamp, not a sort.** A sort would reorder the *values* away from the
positions a hand-edited preset paired them with, allocates in the general case, and costs something on
the common path where the axis is already ordered. The forward pass makes exactly the repair a sort
would make where one is needed and nothing where none is.

**`writeTo()` writes every element, including the inactive ones past the count.** An entry that kept a
longer curve's tail could have it resurrected wholesale by an active count arriving from a preset,
which would present as points the user never drew.

**One entry per block, not one entry with a block lane.** The active count is a *per-entry* number, so
two blocks sharing an entry could not hold curves of different lengths. Separate entries also give
each block its own version counter, so editing one block's curve does not tell the other four's
editors to repaint — the same argument that keeps the harmonic volume and phase arrays apart.

**The default shape constant is duplicated, deliberately, and the duplication cannot drift.**
`DomainStateConfigs` is the parameter tier and cannot include `Modulation/` without becoming the first
upward include in `Core/`, so it authors `0.5f` itself. This file includes both and `static_assert`s
that the two agree, which turns a drift into a build failure rather than into every fresh curve
quietly bending.

## History & evolution

**Renamed and moved to `Core/Curve/` on 2026-09-13.** It was `RemapCurve` under the insert that
happened to need it first; the drawable LFO is its second consumer, and a shared type named after
one of them would have read as the wrong thing at every LFO call site.

The same commit separated the type's storage from the entry's length. `maxPoints` is now the shared
32 every curve carries, and each instance holds a `capacity` that `readFrom()` takes from its own
entry's element count -- so a curve read out of the insert's sixteen-point entry refuses a
seventeenth point rather than growing past what that entry can store it back into.

**Created 2026-09-06**, as the first chapter of the remap insert.

**It arrived with a change to the domain-state registry**, which is not incidental. `resetToDefault()`
restored an entry's active count to its *element count* — correct for every fixed-length entry that
existed, and wrong for the first variable-length one: a reset curve would have come back with sixteen
live points rather than the two it starts life with. `EntryDeclaration` gained `defaultActiveCount`,
negative meaning "all of them", so every existing declaration behaves exactly as it always did.

**The rejected alternative to that was defaulting the curve to a full sixteen points** spread evenly
across the axis, flat at the neutral value. It is a legal curve and it sidesteps the registry change
entirely. It was rejected because a user opening a fresh editor would meet fifteen handles they have
to clear before they can add one of their own.

## Open questions / friction with Plugin-vision

- **Sixteen points is authored, not measured.** It is a starting point; the entry is allocated once at
  construction, so raising it costs every block the extra points whether or not they are used.
- **The X axis's *meaning* is not here.** How a harmonic index becomes a position on this axis is the
  insert's decision, not the curve's — see
  [`docs/human-documentation/src/Generate/Overtone/Inserts/RemapInsert.md`](docs/human-documentation/src/Generate/Overtone/Inserts/RemapInsert.md).

## Reference

`RemapCurve::Point`
- `x` — position along the axis, 0..1.
- `y` — what that position evaluates to, 0..1.
- `shape` — the bend of the segment *leaving* this point. The last point's is stored and never read.

`RemapCurve`
- `maxPoints` / `minPoints` — the capacity, and the two pinned endpoints that are the fewest a curve
  can be reduced to.
- `RemapCurve()` — two pinned endpoints, flat at the declared neutral value.
- `getPointCount()` / `getPoint(int)` — an out-of-range index answers with a default point, not an
  assertion.
- `valueAt(float)` — total on 0..1, always finite, allocation-free, audio-thread safe.
- `addPoint(float, float)` — returns the new index, or -1 when the curve is full.
- `removePoint(int)` — refuses the two endpoints.
- `movePoint(int, float, float)` — clamps rather than reorders; an endpoint moves vertically only.
- `setSegmentShape(int, float)` — the segment index is the index of the point it starts at.
- `readFrom(...)` / `writeTo(...)` — one domain-state entry, active count included. Reading is
  audio-thread safe; writing is message thread only.

## Source files

**Documents this file:**
- [`src/Core/Curve/DrawableCurve.h`](src/Core/Curve/DrawableCurve.h)
- [`src/Core/Curve/DrawableCurve.cpp`](src/Core/Curve/DrawableCurve.cpp)

**Related — source for files this doc refers to:**
- [`src/Modulation/EnvelopeCurve.h`](src/Modulation/EnvelopeCurve.h)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
