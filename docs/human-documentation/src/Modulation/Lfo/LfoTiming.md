# LfoTiming

## Related docs

- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/Lfo/LfoOscillator.md`](docs/human-documentation/src/Modulation/Lfo/LfoOscillator.md)
- [`docs/human-documentation/src/Modulation/Lfo/LfoComponent.md`](docs/human-documentation/src/Modulation/Lfo/LfoComponent.md)
- [`docs/human-documentation/src/Core/Timing/TempoSource.md`](docs/human-documentation/src/Core/Timing/TempoSource.md)
- [`docs/glossary.md#timebase`](docs/glossary.md#timebase)
- [`docs/glossary.md#trigger-mode`](docs/glossary.md#trigger-mode)
- [`docs/conventions.md`](docs/conventions.md)

## Role

The LFO's timing vocabulary: the two frozen enums, the beat-division table, and the one function that
turns a timebase, a rate and a tempo into cycles per second.

## Design reasoning

**Timebase and trigger are two enums rather than one mode list, and that is the file's central
decision.** They are orthogonal: a timebase decides how long a cycle is, a trigger decides where its
phase starts, and every one of the twelve combinations is meaningful. Folding them into one list
would have produced twelve enumerators that a reader has to decompose mentally, and adding a
thirteenth timebase would then mean adding three enumerators rather than one. The two names were
chosen so they cannot be confused for each other at a call site.

**The division table is frozen because the stored value is an index into it.** A preset holds `4`,
not `"1/4"`, so inserting a division in the middle would repoint every saved patch at a different
tempo. Appending is safe and is the only permitted edit. The alternative — storing the division as
its length in quarters — was not taken: a float in a preset would be exact for the seven entries
today and would still have to be matched back to a table position to drive the dropdown.

**One function computes the rate for all four timebases.** The dotted and triplet flavours differ
from the straight one by a single multiplier, and a codebase where a dotted rate could be computed
in two places is a codebase where the two eventually disagree. `cycleQuarters()` sits beside it for
the transport path only, which needs a cycle's length in *quarters* rather than in seconds: routing
that through a tempo and back would be the same number computed twice.

**A non-positive tempo falls back rather than returning zero or infinity.** A division divided by a
stopped tempo is not a rate, and the caller divides a duration by the result — so the function is
written to return a positive value for every input, which is what lets the call site have no guard.
The fallback is `TempoSource::fallbackBpm`, the same number every other tempo consumer in the plugin
lands on when the host reports none.

**It is a class with a deleted constructor rather than a namespace**, per
[`docs/conventions.md`](docs/conventions.md)'s settled rule; the two enums stay outside it because an
enum is already its own scope, which is the arrangement
[`ModulationTargets`](docs/human-documentation/src/Modulation/ModulationTargets.md) uses.

## History & evolution

Created 2026-09-13, as chapter 1 of the modulation plan set's fourth plan — the first LFO file
written. Nothing has been revised yet.

Two shapes changed between the plan and the code, both in this session and both recorded in the
plan's Status:

- The plan declared `lfoDivisionQuarters`, `lfoDivisionNames` and `lfoCyclesPerSecond` at file scope.
  `docs/conventions.md` settled on 2026-09-05 that a scope of shared functions and constants is a
  class with a deleted constructor, so they became `LfoTiming::` members. The plan predated nothing
  here; it simply restated the older spelling.
- `cycleQuarters()` was not in the plan. It was added when the transport branch of
  [`LfoOscillator`](docs/human-documentation/src/Modulation/Lfo/LfoOscillator.md) turned out to need
  a cycle's length in quarters, which `cyclesPerSecond()` had already computed and thrown away.

The three `static_assert`s tying the enums to their domain-state entries' declared ranges follow the
precedent `ModulationTargets` set for the assignment entry: the parameter tier cannot include
`Modulation/`, so the ceilings are authored in both places and the assert is what stops them
drifting.

## Open questions / friction with Plugin-vision

`LfoTimebase` names two entries it does not yet carry. Keytrack (a rate that follows the played note)
and Note Length (a cycle that spans the note's own duration) are both expected, and the enum's
comment says so — the order is frozen precisely so they can append. Neither is designed yet.

## Reference

Exhaustive.

**`LfoTimebase`** — file-scope enum, stored as a number: `Hertz`, `Beat`, `BeatDotted`,
`BeatTriplet`.

**`LfoTrigger`** — file-scope enum, stored as a number: `Note`, `Free`, `Transport`.

**`LfoTiming`** — the named scope:

- `LfoTiming() = delete` — the type is a scope, never an object.
- `divisionQuarters` — the seven divisions, longest first, as their length in quarter notes.
- `divisionNames` — the label each division shows, in the same order.
- `divisionCount` — how many the table holds, and so the division entry's declared ceiling.
- `timebaseMax` — the highest number `LfoTimebase` stores.
- `triggerMax` — the highest number `LfoTrigger` stores.
- Three `static_assert`s tying those three ceilings to `DomainStateConfigs`' authored copies.
- `cyclesPerSecond(timebase, rateHz, division, bpm)` — how many cycles pass per second.
- `cycleQuarters(timebase, division)` — one cycle's length in quarter notes; zero for `Hertz`.

File-local to the `.cpp`: `dottedMultiplier` (1.5), `tripletMultiplier` (2/3), `secondsPerMinute`.

## Source files

**Documents this file:**

- [`src/Modulation/Lfo/LfoTiming.h`](src/Modulation/Lfo/LfoTiming.h)
- [`src/Modulation/Lfo/LfoTiming.cpp`](src/Modulation/Lfo/LfoTiming.cpp)

**Related — source for files this doc refers to:**

- [`src/Modulation/Lfo/LfoOscillator.h`](src/Modulation/Lfo/LfoOscillator.h)
- [`src/Modulation/ModulationTargets.h`](src/Modulation/ModulationTargets.h)
- [`src/Core/Timing/TempoSource.h`](src/Core/Timing/TempoSource.h)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)

## Envelope (2026-10-03)

`LfoTrigger::Envelope` is appended as 3 because the trigger entry stores a number and its order is frozen.
