# ModulatedRead.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md).
- What builds one: [`docs/human-documentation/src/Modulation/ModulationRouter.md`](docs/human-documentation/src/Modulation/ModulationRouter.md).
- The numbering a read is asked for by: [`docs/human-documentation/src/Modulation/ModulationTargets.md`](docs/human-documentation/src/Modulation/ModulationTargets.md).

## Role
One consumer's cached route to a modulated value: where the base lives, where the resolved value lives,
and whether anything is driving it.

## Design reasoning

**It is cached once and held forever.** Every address it carries is fixed for the router's lifetime, so
nothing has to be re-resolved when an assignment is created or removed — which is the same arrangement
`OvertoneEngine` already uses for its per-harmonic `std::atomic<float>*` pointers, and for the same
reason: a per-block lookup by name was a thousand heap allocations on the audio thread.

**The branch is deliberate, and it is the cheap half of the whole design.** An unmodulated target costs
one relaxed load and one predictable compare. That is what keeps the router's cost proportional to what
is actually assigned rather than to how many targets exist — and there are 59 of them for two
modulators, so the common case is overwhelmingly "nothing drives this".

**A struct of three pointers rather than a call back into the router.** A consumer asking the router per
read would pay a lookup per read and would have to hold a reference to it; this way the consumer holds a
value and the router holds the storage. It also means a consumer can be unit-tested with a hand-built
read over its own floats.

**An unresolved read answers zero rather than faulting.** A default-constructed one, or one for a target
whose owner does not exist yet, has a null base. The guard is one compare on a pointer that never changes
for the object's life, so it costs a perfectly predicted branch — and without it the "declare the number
before the owner exists" rule the target list depends on would be a crash waiting for a consumer.

## History & evolution

**Created 2026-09-13**, alongside the router. It has no history before that.

The null guard in `valueFor()` was not in the plan's own snippet, which stated `base` as never null on a
resolved read and left an unresolved one undefined. It was added when the router turned out to need
genuinely unbound targets — the LFO's two, declared before the LFO exists.

## Open questions / friction with Plugin-vision

- **Nothing holds one yet.** The first consumers arrive when the engine is rewired; until then the shape
  is asserted by the router's own suite rather than by a caller.
- **`resolved` is a bare `const float*` into a shared row.** It is only meaningful while `assignments` is
  above zero, and nothing in the type enforces that — the contract is the comment.

## Reference

**Fields:**
- `base` — `const std::atomic<float>*`, the unmodulated value in the target's own plain units.
- `resolved` — `const float*`, this target's row, `maxVoices + 1` wide. Meaningful only while
  `assignments` is above zero.
- `assignments` — `const std::atomic<int>*`, how many live assignments drive this target.

**Reads:**
- `valueFor(int voice)` — the value `voice` should use this chunk, in plain units. `voice` is
  `0..maxVoices-1`, or `ModulationRouter::voicelessIndex` for a consumer with no voice, which reads the
  last-triggered voice's value. Inline; audio-thread safe; allocates nothing.

## Source files

**Documents this file:**
- [`src/Modulation/ModulatedRead.h`](src/Modulation/ModulatedRead.h)

**Related — source for files this doc refers to:**
- [`src/Modulation/ModulationRouter.h`](src/Modulation/ModulationRouter.h)
- [`src/Modulation/ModulationTargets.h`](src/Modulation/ModulationTargets.h)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
