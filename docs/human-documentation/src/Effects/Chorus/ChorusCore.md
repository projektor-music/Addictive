# ChorusCore

## Related docs

- [`ChorusEffect`](docs/human-documentation/src/Effects/Chorus/ChorusEffect.md)
- [`ChorusVisualizerComponent`](docs/human-documentation/src/Effects/Chorus/ChorusVisualizerComponent.md)

## Role

The chorus's DSP, free of any processor.

## Design reasoning

- Chorus and flanger are separate effects because they are fundamentally different effects, and the demo ships the chorus only (developer, 2026-10-16 grilling).
- Vibrato becomes its own later effect rather than a chorus mode (2026-10-16 grilling).
- Drift is a seeded random walk, because renders must reproduce exactly.
- It lives outside the processor so its delay is testable without a graph.

## History & evolution

- Created 2026-10-17 by the effects set's Chorus plan.

## Reference

- `Settings`, `prepare()`, `reset()`, `process()`, `voiceDelayMs()`, `voicePan()`, `voiceCount()`.
- Private: `lfo()`, `delayForLfo()`, `nextRandom()`, the line, phases, drift state and wet filters.

## Source files

**Documents this file:**
- [`src/Effects/Chorus/ChorusCore.h`](src/Effects/Chorus/ChorusCore.h)
- [`src/Effects/Chorus/ChorusCore.cpp`](src/Effects/Chorus/ChorusCore.cpp)
