# ReverbCore

## Related docs

- [`ReverbVoicings`](docs/human-documentation/src/Effects/Reverb/ReverbVoicings.md)
- [`ReverbEffect`](docs/human-documentation/src/Effects/Reverb/ReverbEffect.md)
- [`GranularPitchShifter`](docs/human-documentation/src/Effects/Dsp/GranularPitchShifter.md)

## Role

The reverb's DSP, free of any processor.

## Design reasoning

- The tail is two FDN groups, a short and a long one, because that is the only way to draw a two-slope decay from one engine.
- Each group's output is normalised by the root of 1 - g^2 at its mean line gain, so short lines with long decays keep the level steady.
- Plate has no early reflections, so Early/Late is ignored there (2026-10-16 grilling).
- Gated and Reverse are tap networks, because they are latency-free and the classic way to fake a reverse in real time.
- The tap gains are normalised to unit energy and jittered from fixed seeds, so every tonality plays at one level and every render matches.
- It lives outside the processor so its decay time is testable without a graph.

## History & evolution

- Created 2026-10-17 by the effects set's Reverb plan with the six space modes.
- The reverb special-modes plan added Shimmer's pitch-shifted feedback and the Gated and Reverse tap network on 2026-10-17.

## Reference

- `Settings`, `prepare()`, `reset()`, `process()`, `lineGain()`, `erTap()`, `tailLevel()`, `tapLengthMs()`.
- Private: `allpass()`, `groupDecays()`, `rebuildTaps()`, `resetFdn()`, the FDN lines and filters, the diffusers, the shifters, the tap buffers and the pre-delay.

## Source files

**Documents this file:**
- [`src/Effects/Reverb/ReverbCore.h`](src/Effects/Reverb/ReverbCore.h)
- [`src/Effects/Reverb/ReverbCore.cpp`](src/Effects/Reverb/ReverbCore.cpp)
