# EqBand

## Related docs

- [`SvfCore`](docs/human-documentation/src/Effects/Dsp/SvfCore.md)
- [`OnePoleTpt`](docs/human-documentation/src/Effects/Dsp/OnePoleTpt.md)
- [`EqEffect`](docs/human-documentation/src/Effects/Eq/EqEffect.md)

## Role

One EQ band on one channel.

## Design reasoning

- Cuts are Butterworth cascades with the sharpest stage scaled by Q / 0.7071, so Q still shapes a steep cut's knee (2026-10-16 grilling).
- The tilt is a first-order pair crossing at the band frequency, half the gain down below and half up above (2026-10-16 grilling).
- One stage plan feeds both setup() and magnitudeDb(), so the curve cannot drift from the sound.
- The Butterworth Qs are a constant table, so setup() never allocates on the audio thread.

## History & evolution

- Created 2026-10-17 by the effects set's EQ plan.

## Reference

- `Settings`, `reset()`, `setup()`, `process()`, `magnitudeDb()`, `butterworthQs()`.

## Source files

**Documents this file:**
- [`src/Effects/Eq/EqBand.h`](src/Effects/Eq/EqBand.h)
- [`src/Effects/Eq/EqBand.cpp`](src/Effects/Eq/EqBand.cpp)
