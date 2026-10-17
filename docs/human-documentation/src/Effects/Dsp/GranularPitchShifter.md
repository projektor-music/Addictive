# GranularPitchShifter

## Related docs

- [`ReverbCore`](docs/human-documentation/src/Effects/Reverb/ReverbCore.md)

## Role

One channel of a two-grain granular pitch shifter.

## Design reasoning

- Shimmer is the FDN with a pitch shifter in its feedback loop (2026-10-16 grilling).
- Two 80 ms Hann grains half a grain apart always weigh to 1, so the shift has no level ripple.

## History & evolution

- Created 2026-10-17 by the effects set's reverb special-modes plan.

## Reference

- `prepare()`, `reset()`, `setSemitones()`, `process()`.
- Private: `readBehind()`, the buffer and grain phase.

## Source files

**Documents this file:**
- [`src/Effects/Dsp/GranularPitchShifter.h`](src/Effects/Dsp/GranularPitchShifter.h)
- [`src/Effects/Dsp/GranularPitchShifter.cpp`](src/Effects/Dsp/GranularPitchShifter.cpp)
