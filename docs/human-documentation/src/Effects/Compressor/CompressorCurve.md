# CompressorCurve

## Related docs

- [`CompressorEffect`](docs/human-documentation/src/Effects/Compressor/CompressorEffect.md)
- [`CompressorGraphComponent`](docs/human-documentation/src/Effects/Compressor/CompressorGraphComponent.md)

## Role

The compressor's static curve and gain smoothing, as pure functions.

## Design reasoning

- Downward and upward compression live in one curve in every mode (2026-10-16 grilling).
- The upward boost is capped at +24 dB and fades out between -80 and -90 dB, so silence is never pumped up.
- The processor and the graph share these functions, so the drawn curve is what the audio gets.
- Glue reaches its triple release at 12 dB of reduction, and Opto switches from fast to slow release at 3 dB down.

## History & evolution

- Created 2026-10-17 by the effects set's Compressor plan.

## Reference

- `Settings`, `effectiveKneeDb()`, `downwardDb()`, `upwardBoostDb()`, `gainDb()`, `coefficient()`, `smooth()`.

## Source files

**Documents this file:**
- [`src/Effects/Compressor/CompressorCurve.h`](src/Effects/Compressor/CompressorCurve.h)
- [`src/Effects/Compressor/CompressorCurve.cpp`](src/Effects/Compressor/CompressorCurve.cpp)
