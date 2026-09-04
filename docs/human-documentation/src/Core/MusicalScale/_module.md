# MusicalScale — module doc

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The one file here: [`docs/human-documentation/src/Core/MusicalScale/MusicalScale.md`](docs/human-documentation/src/Core/MusicalScale/MusicalScale.md).
- Its first consumer, and the only one today: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- The component that owns the settings it reads: [`docs/human-documentation/src/Graphics/Units/MusicalScaleComponent.md`](docs/human-documentation/src/Graphics/Units/MusicalScaleComponent.md).
- [`docs/glossary.md`](docs/glossary.md) — **Key / Scale / Mode**, **Scale snap pipeline**.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §8 — the scale system's locked decisions, three of which this work deliberately diverges from.

## Role
**The pitch arithmetic every scale consumer shares.** Which pitches a key, interval collection and rotation admit, and which of them a played note is pulled to.

## Design reasoning

**The folder exists because more than one thing has to agree about this, and they must never disagree.** Today the engine snaps a played note and nothing else asks. Tomorrow a keyboard strip dims the keys that are out of scale (§4.7), an arpeggiator quantizes to the same set (§6.1.1), a scale-repeater effect uses it, and so does the Random Pitcher. A second implementation on any of those sides would be a defect even if it were correct the day it was written — the same reasoning that keeps [`EnvelopeCurve`](docs/human-documentation/src/Modulation/EnvelopeCurve.md) out of both the DSP and the graph, and [`WaveformReconstruction`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md) out of both the display and the engine.

*Rejected: putting the arithmetic inside `OvertoneEngine`* — the smallest change today, and it makes every future consumer either reach into the engine or write its own copy.

**It is in `Core/` rather than beside its one caller for the same reason `Core/Analysis/` is.** A pure function over pitches is testable; the same logic inside an engine that also allocates voices and runs a recurrence is not. The whole of `MusicalScaleTests` runs without an engine, a component or a mouse, which is what let it be written before the implementation and verified red against a deliberately neutered `snap()`.

**One file, one class, and it is deliberately not a namespace.** It is the first new instance of the 2026-09-05 rule that a scope holding shared functions is a class with a deleted constructor rather than a namespace — see [`docs/conventions.md`](docs/conventions.md). Chapter 1 of the plan this came from converted the seven existing scopes first, specifically so this one would be born in the shape the codebase was moving toward.

## Testing

`MusicalScaleTests` covers it entirely, as properties over all 408 (key, collection, rotation) combinations rather than as tables of expected pitches. See that file's own doc for why.

## History & evolution

**Created 2026-09-05**, as Chapter 2 of the per-oscillator musical scale plan, before anything consumed it. That ordering was deliberate and matches what `Core/Analysis/` did: the hardest correctness lives here, and "the pitch sounds wrong" is a bad place to discover an off-by-one in a rotation when every layer between the bug and the symptom is also new.

## Open questions / friction with Plugin-vision

- **There is one consumer.** Everything about this folder being *general* is currently a claim about the API rather than an observed fact, and the first thing that will test it is the keyboard strip or the arpeggiator.
- **Every collection is 12-TET.** The cents representation and the `double` signature exist so a Scala-imported collection drops in with no data-model change, but nothing has yet asked for one, so the future-proofing is untested by anything but its own shape.
- **No tuning reference lives here.** Nothing in this folder knows what A4 is, or what a frequency is at all. Where the 440 Hz reference should eventually be configured is [`docs/plugin-vision.md`](docs/plugin-vision.md) §23's open item, and a scale system is the feature that makes a user notice it.

## Reference

- [`docs/human-documentation/src/Core/MusicalScale/MusicalScale.md`](docs/human-documentation/src/Core/MusicalScale/MusicalScale.md) — `snap()`, `contains()`, `modeCount()` and the three naming functions.

## Source files

**Related — source for files this doc refers to:**
- [`src/Core/MusicalScale/MusicalScale.h`](src/Core/MusicalScale/MusicalScale.h)
- [`src/Core/MusicalScale/MusicalScale.cpp`](src/Core/MusicalScale/MusicalScale.cpp)
- [`src/Tests/UnitTests/MusicalScaleTests.cpp`](src/Tests/UnitTests/MusicalScaleTests.cpp)
