# ModulationSource.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md).
- What drives it: [`docs/human-documentation/src/Modulation/ModulationRouter.md`](docs/human-documentation/src/Modulation/ModulationRouter.md).
- The first thing that will implement it: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrEnvelope.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrEnvelope.md).

## Role
What a modulator implements so the router can drive it, and nothing more — plus `ModulationContext`,
the block's transport, which is handed to every source rather than reached for.

## Design reasoning

**It is deliberately the narrowest thing that can still be a modulator.** Prepare, reset, two note
calls, advance, read, and one question about voicing. It cannot reach a registry, cannot resolve a
handle and does not know what it drives — the same discipline `AhdsrEnvelope` already follows, and for
the same reason: a source that could reach the plugin's state would be a source that could not be
unit-tested without building one.

**Per-voice is the universal default, and a shared source is the exception that says so.** `isPerVoice()`
returning false means the router asks once and every voice reads the same number. Making sharing the
opt-out rather than the opt-in means a new source that forgets to answer the question gets the correct
behaviour for an envelope, which is the shape most modulators have.

**`advance()` takes a sample count rather than reading a clock.** The router owns the chunk grid, so a
source is told how far to move rather than deciding — which is what makes the same preset render
identically at any buffer size. A source that consulted a clock of its own would reintroduce exactly the
block-size dependence the grid exists to remove.

**`ModulationContext` is a struct by const reference, not four parameters and not a cached copy.** One is
built per block and handed to every source, the same arrangement `AhdsrEnvelope::Settings` uses. The
alternative — each source caching its own copy of the same four numbers — is four places for a stale
tempo to live.

**`samplesElapsed` counts from the start of the render, not from the transport.** A free-running LFO
needs a phase that is reproducible across a re-render, and the host's own position is not that: it jumps
on a locate and stands still while stopped.

**The destructor is defined out of line.** It is a polymorphic base, so that anchors the vtable to one
translation unit rather than emitting it in every one that includes the header — the project's rule for
bases, as distinct from leaves, which declare no destructor at all.

## History & evolution

**Created 2026-09-13**, alongside the router. It has no history before that.

Nothing implements it yet. `AhdsrEnvelope` is the intended first implementer and is not wired to it in
this commit — the substrate landed headless on purpose, so a wrong interface could still be replaced
cheaply.

## Open questions / friction with Plugin-vision

- **There is no way for a source to report that it has finished.** An envelope that has fully released is
  indistinguishable from one holding zero, which the voice allocator will eventually want to know.
- **`valueFor()` is declared 0..1 by comment alone.** Nothing clamps it, and a source returning outside
  that range would push a bipolar assignment past its own bounds before the router's single clamp catches
  it.
- **The context carries no time signature.** A tempo-synced LFO over anything but 4/4 will need one.

## Reference

**`struct ModulationContext`:**
- `bpm` — 120 by default.
- `ppqPosition` — the host's transport position in quarter notes.
- `isPlaying`.
- `samplesElapsed` — `juce::int64`, samples rendered since the render started.

**`class ModulationSource`** — pure virtual throughout.
- `~ModulationSource()` — defined out of line, to anchor the vtable.
- `prepare(double sampleRate)` — message thread; stores the rate and returns to a defined start state.
- `reset()` — returns to the state `prepare()` leaves.
- `noteOn(int voice)` / `noteOff(int voice)` — a shared source may ignore the index.
- `advance(int samples, const ModulationContext&)` — audio thread; `samples` is 1 ..
  `Constants::modulationChunkSamples`. Must allocate nothing.
- `valueFor(int voice)` — the current output, 0..1. A shared source ignores `voice`.
- `isPerVoice()` — whether each voice reads its own value.

## Source files

**Documents this file:**
- [`src/Modulation/ModulationSource.h`](src/Modulation/ModulationSource.h)
- [`src/Modulation/ModulationSource.cpp`](src/Modulation/ModulationSource.cpp)

**Related — source for files this doc refers to:**
- [`src/Modulation/ModulationRouter.h`](src/Modulation/ModulationRouter.h)
- [`src/Modulation/Ahdsr/AhdsrEnvelope.h`](src/Modulation/Ahdsr/AhdsrEnvelope.h)
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)

## noteOnContinuing() (2026-10-03)

A legato note-on hands a voice another voice's running state instead of restarting it, so modulations between notes played together stay in sync even when they were triggered at different moments.
