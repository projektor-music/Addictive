# OnePoleTpt

## Related docs

- [`EqBand`](docs/human-documentation/src/Effects/Eq/EqBand.md)
- [`SvfCore`](docs/human-documentation/src/Effects/Dsp/SvfCore.md)

## Role

One channel of a first-order zero-delay low/high pass.

## Design reasoning

- The EQ's 6 dB cuts and its tilt need a true first-order slope, which the second-order SVF cannot give.
- Its magnitude uses the same prewarped gain as its setup, so the drawn curve is the filter.

## History & evolution

- Created 2026-10-17 by the effects set's EQ plan.

## Reference

- `reset()`, `setup()`, `process()`, `magnitudeDb()`, `Outputs`.

## Source files

**Documents this file:**
- [`src/Effects/Dsp/OnePoleTpt.h`](src/Effects/Dsp/OnePoleTpt.h)
- [`src/Effects/Dsp/OnePoleTpt.cpp`](src/Effects/Dsp/OnePoleTpt.cpp)

`response()` exposes the complex response `magnitudeDb()` was built on, so the Filter's display can multiply the pole into its curve (TODO 2026-10-18).
