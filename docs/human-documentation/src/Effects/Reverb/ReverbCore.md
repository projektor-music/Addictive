# ReverbCore

## Related docs

- [`ReverbVoicings`](docs/human-documentation/src/Effects/Reverb/ReverbVoicings.md)
- [`ReverbEffect`](docs/human-documentation/src/Effects/Reverb/ReverbEffect.md)

## Role

The reverb's DSP, free of any processor.

## Design reasoning

- The tail is two FDN groups, a short and a long one, because that is the only way to draw a two-slope decay from one engine.
- Each group's output is normalised by the root of 1 - g^2 at its mean line gain, so short lines with long decays keep the level steady.
- Plate has no early reflections, so Early/Late is ignored there (2026-10-16 grilling).
- It lives outside the processor so its decay time is testable without a graph.

## History & evolution

- Created 2026-10-17 by the effects set's Reverb plan.

## Reference

- `Settings`, `prepare()`, `reset()`, `process()`, `lineGain()`, `erTap()`, `tailLevel()`.
- Private: `allpass()`, `groupDecays()`, the FDN lines and filters, the diffusers, the pre-delay and the duck envelope.

## Source files

**Documents this file:**
- [`src/Effects/Reverb/ReverbCore.h`](src/Effects/Reverb/ReverbCore.h)
- [`src/Effects/Reverb/ReverbCore.cpp`](src/Effects/Reverb/ReverbCore.cpp)
