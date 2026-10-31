# ModulationTargets.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md).
- What consumes the numbering: [`docs/human-documentation/src/Modulation/ModulationRouter.md`](docs/human-documentation/src/Modulation/ModulationRouter.md).
- Where an assignment's target number is stored: [`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md).
- The parameter IDs the numbers resolve against: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).

## Role
Every value the modulation router can drive, and the number each one is stored as — plus the identity
of each modulator, numbered the same way and for the same reason.

## Design reasoning

**The numbers are authored, not derived, and that is the whole point of the file.** An assignment is
serialized as its target's number, so anything the number is computed *from* becomes load-bearing the
moment a preset is saved. Declaration order, parameter-registration order and a name hash were all
rejected for the same reason: each is something a later refactor is free to change, and each would
silently repoint a saved patch at a different control rather than failing. New targets append; a removed
target's number is retired and never handed out again.

**The gaps between families are deliberate.** Each family owns a numbered block with room to grow, so
adding a sixth tuning parameter does not push the insert numbers along — which it would have to be
allowed to do if the numbering were dense.

**The insert blocks are computed rather than listed.** Five blocks of eight numbers would be forty
enumerators differing only in an index, which is exactly the shape a copy-paste error survives in. One
base, one stride and four helpers make a block's numbering impossible to get right in one place and
wrong in another. The stride is sixteen for eight numbers in use, so a block can double what it carries
without moving any later block — and since the numbers are frozen, room left unused now is the only room
there will ever be.

**Harmonic arrays are permanently absent, not merely unimplemented.** A target per partial would be 512
targets per array, and `Constants::maxModulationAssignments` is 128 — a user could assign three
harmonics before the list was full. Harmonic-domain modulation reaches the arrays through the insert
slots' own parameters instead, which act as the intermediary: one assignment onto a remap depth moves
every harmonic the curve touches.

**The two enums sit at file scope while the helpers sit in a class.** The project's rule is that a scope
holding shared functions or constants is a class with a deleted constructor; an `enum class` is already
its own scope, so nesting it inside another would say it twice — the same arrangement `ParameterScope`
uses. The helpers and the two strides are what the class is for.

**A `static_assert` ties the largest target number to what an assignment can store.** The assignment
entry's declared range is authored in the parameter tier, which cannot include this header — so widening
the target list past what a lane can hold fails the build here rather than clamping a target number on
load.

## History & evolution

**Created 2026-09-13**, in the chapter that landed the modulation substrate headless. It has no history
before that.

The `Lfo1_*` numbers were declared in that same commit despite nothing owning those parameters yet, which
was a decision rather than an oversight: the numbering is frozen, so it is authored once in full and the
router simply leaves an unbound target unroutable until its owner exists.

## Open questions / friction with Plugin-vision

- **The list is single-oscillator throughout.** Every `Osc1_*` name assumes one generator; the vision has
  eight slots, and what their target numbers look like is not decided. The `Osc1_` prefix is there so the
  answer can be "another block per slot" rather than a rename.
- **A removed target's number has no record.** The rule is that retired numbers are never reused, but
  nothing enforces it — there is no retired list, only this paragraph.

## Reference

**`enum class ModTarget : int`** — file scope. `None = 0`; tuning 1–5; harmonic basics 16–18; output
module 32–34; the anchor envelope's eight parameters 48–55; LFO 1's two 64–65; `Osc1_InsertBase = 128`.

**`enum class ModulationSourceId : int`** — file scope. `None = 0`, `AmpEnv = 1`, `Lfo1 = 2`.

**`class ModulationTargets`** — deleted constructor.
- `insertTargetStride` — 16.
- `insertParamTargetOffset` — 3, since the three depths come first.
- `insertBlockBase(int block)` — `Osc1_InsertBase + block * insertTargetStride`.
- `insertDepthVolumeTarget(int)` / `insertDepthPhaseTarget(int)` / `insertDepthRatioTarget(int)` — the
  block's base, +1 and +2.
- `insertParamTarget(int block, int index)` — base + offset + index.
- `largestTargetNumber` — the last block's last parameter, 199 as the plugin stands.

## Source files

**Documents this file:**
- [`src/Modulation/ModulationTargets.h`](src/Modulation/ModulationTargets.h)

**Related — source for files this doc refers to:**
- [`src/Modulation/ModulationRouter.h`](src/Modulation/ModulationRouter.h)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/Tests/UnitTests/ModulationTargetsTests.cpp`](src/Tests/UnitTests/ModulationTargetsTests.cpp)

## The clip targets (2026-09-30)

`Osc1_OutputHardClip` (35) and `Osc1_OutputSoftClip` (36) complete block 3: all four output switches are targets, for the reason mute already is.

## Amount targets (2026-10-24)

2026-10-24: every target has an amount target at `X + amountTargetOffset`, because the developer wanted a Mod Matrix strip's amount to be modulatable and frozen numbers are what an assignment stores.

**Depth targets numbered by occurrence (2026-10-29).** A depth number now encodes (target, modulator, occurrence) with `maxAssignmentsPerPair` = 4 copies per pair, because the developer wants one copy's range modulatable through its depth by another modulator; saved depth assignments renumber, which the presets-may-break convention allows.

## 2026-10-31: the modulator pools

- New source ids got a second depth-number family above `extendedDepthOffset`, because widening `depthSourceStride` would have moved every saved depth number.
- The envelopes own a block at `envelopeTargetBase`, computed like the insert blocks, with a doubled stride for room.
- LFO 2 onward own a block at `lfoTargetBase`, because LFO 1's frozen pair has no room for siblings.


**2026-10-31:** Generators 2 to 8 are generator 1's frozen numbers moved up by whole strides above the effect family.
