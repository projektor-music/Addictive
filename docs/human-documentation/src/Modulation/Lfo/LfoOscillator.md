# LfoOscillator

## Related docs

- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/ModulationSource.md`](docs/human-documentation/src/Modulation/ModulationSource.md)
- [`docs/human-documentation/src/Modulation/ModulationRouter.md`](docs/human-documentation/src/Modulation/ModulationRouter.md)
- [`docs/human-documentation/src/Modulation/Lfo/LfoTiming.md`](docs/human-documentation/src/Modulation/Lfo/LfoTiming.md)
- [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrEnvelope.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrEnvelope.md)
- [`docs/human-documentation/src/Core/Curve/DrawableCurve.md`](docs/human-documentation/src/Core/Curve/DrawableCurve.md)
- [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md)
- [`docs/glossary.md#trigger-mode`](docs/glossary.md#trigger-mode)
- [`docs/glossary.md#handle`](docs/glossary.md#handle)

## Role

The drawable LFO's DSP: the first implementation of
[`ModulationSource`](docs/human-documentation/src/Modulation/ModulationSource.md), reading a
[`DrawableCurve`](docs/human-documentation/src/Core/Curve/DrawableCurve.md) at a phase it advances
itself.

## Design reasoning

**It holds a phase per voice AND one shared phase, always — and that is what collapses three trigger
modes into one small state.** The obvious shape is a mode field that decides which phase to keep; the
cost is that switching mode mid-note has to *build* the state it was not keeping, from nothing, and
there is no honest value to build it from. Keeping both means the trigger mode selects only which one
a voice reads: Note reads the voice's own, Free reads the shared one, Transport recomputes the shared
one from the bar position instead of advancing it. A mode switch is then free and continuous, at the
cost of 32 floats that are sometimes unread.

**The curve is reloaded on a version counter, not per chunk.** Copying 32 points of three lanes out
of domain state on every advance is 96 atomic loads for a shape that changes when a user drags a
handle. Gating on the entry's own version counter reduces the steady state to one relaxed load. The
`hasLoadedCurve` flag sits beside the version because a freshly constructed entry legitimately reads
version 0, which a zero-initialised `lastCurveVersion` would take for "already up to date" — the LFO
would then draw `DrawableCurve`'s flat default until the user first touched the curve.

**Determinism is a hard requirement, for the reason it is on
[`AhdsrEnvelope`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrEnvelope.md).** Nothing here
reads a clock or a random source, `reset()` returns every phase to zero, and the free phase is an
accumulator rather than a function of wall time. Without that no null-test baseline involving a
modulated render would mean anything, and the unit suite asserts it rather than the header claiming
it.

**A stopped transport falls back to the accumulator rather than freezing.** A host that is not
playing reports a bar position that does not move, so a phase derived from it would sit still — and
an LFO that stops when the transport stops is indistinguishable from a broken one while a user is
auditioning. The same fallback covers `Hertz` under `Transport`, which has no cycle length in
quarters to divide a bar position by.

**Wrapping is `std::fmod`, not a subtract-while loop.** A 40 Hz rate against a long chunk can put the
raw phase many cycles past the end, and a loop would then spin on the audio thread. The negative
branch exists for the transport path only, where a bar position before the timeline's origin is a
real position.

**The phases are atomics.** The card draws a playhead off `getPhase()` from the message thread while
the render writes them, and relaxed ordering on both sides is enough: a phase read one chunk stale
draws a marker a pixel behind, which is invisible, and nothing else is ordered against it.

## History & evolution

Created 2026-09-13, as chapter 3 of the modulation plan set's fourth plan. It is the first
`ModulationSource` implementation in the plugin — the interface shipped in plan 3 with nothing behind
it, deliberately, so that the router could be written and tested against fakes before any real
modulator existed.

Two shapes changed between the plan and the code, both in this session and both recorded in the
plan's Status: the phases became atomics once the card's playhead was specified to read them, and the
`hasLoadedCurve` flag was added when the version-0 case was noticed.

The class deliberately does **not** take a `TempoSource`. The tempo arrives in `ModulationContext`,
which the router hands to every source per block — the same argument `AhdsrEnvelope::Settings` is
passed rather than stored: one struct built per block beats a copy per source of the same numbers,
and it keeps the class buildable in a test with no processor.

## Open questions / friction with Plugin-vision

One LFO exists, hard-wired to source id `Lfo1` and to entry ids prefixed `lfo1`. The vision has
several modulators of each type, and nothing here is written for that: the entries would have to
become one strided entry per setting, or one entry family per slot, and
[`ModulationTargets`](docs/human-documentation/src/Modulation/ModulationTargets.md) would need a
numbered block per LFO. That is a real revisit point rather than a gap in this file.

The voiceless read is the router's compromise, not this class's, but it lands here first: a consumer
with no voice of its own reads the last-triggered voice's phase, which on a chord in `Note` mode is
one voice's LFO standing in for all of them.

## Reference

Exhaustive.

**Public:**

- `LfoOscillator(registry, domainState)` — binds the rate parameter and the four entries.
- `prepare(sampleRate)` — stores the rate and resets; a non-positive rate falls back to 44100.
- `reset()` — every phase to zero.
- `noteOn(voice)` — restarts that voice's own phase; ignores an out-of-range index.
- `noteOff(voice)` — does nothing; a cycle has no release.
- `advance(samples, context)` — advances or sets the shared phase, then advances every voice phase.
- `valueFor(voice)` — the curve's value at that voice's phase.
- `isPerVoice()` — true only in `Note`.
- `getPhase(voice)` — that voice's current phase, for the card's playhead; any thread.

**Private:**

- `refreshCurveIfChanged()` — reloads the curve only when the entry's version has moved.
- `currentTrigger()` — the trigger entry's value, clamped into the declared three.
- `domainState` — the registry, by reference.
- `rateParam` — the rate parameter's raw atomic, or nullptr.
- `curveEntry`, `timebaseEntry`, `triggerEntry`, `divisionEntry` — the four handles.
- `curve` — the working copy.
- `lastCurveVersion`, `hasLoadedCurve` — the reload gate.
- `sampleRate` — set by `prepare()`.
- `voicePhases`, `sharedPhase` — both always live; the trigger mode picks which is read.

File-local to the `.cpp`: `wrapPhase()`.

## Source files

**Documents this file:**

- [`src/Modulation/Lfo/LfoOscillator.h`](src/Modulation/Lfo/LfoOscillator.h)
- [`src/Modulation/Lfo/LfoOscillator.cpp`](src/Modulation/Lfo/LfoOscillator.cpp)

**Related — source for files this doc refers to:**

- [`src/Modulation/ModulationSource.h`](src/Modulation/ModulationSource.h)
- [`src/Modulation/ModulationRouter.h`](src/Modulation/ModulationRouter.h)
- [`src/Modulation/ModulationTargets.h`](src/Modulation/ModulationTargets.h)
- [`src/Modulation/Lfo/LfoTiming.h`](src/Modulation/Lfo/LfoTiming.h)
- [`src/Modulation/Ahdsr/AhdsrEnvelope.h`](src/Modulation/Ahdsr/AhdsrEnvelope.h)
- [`src/Core/Curve/DrawableCurve.h`](src/Core/Curve/DrawableCurve.h)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Tests/UnitTests/LfoOscillatorTests.cpp`](src/Tests/UnitTests/LfoOscillatorTests.cpp)

## A continued voice (2026-10-03)

`noteOnContinuing()` copies the held voice's phase, so the two read the same point of the cycle.

## Envelope trigger mode (2026-10-03)

Envelope is per-voice and restarts at note-on like Note, but stops each voice phase at 1 and holds the curve's end until the next note-on, the usual one-shot LFO behaviour.
