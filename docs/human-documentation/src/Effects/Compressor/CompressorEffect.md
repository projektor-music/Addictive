# CompressorEffect

## Related docs

- [`CompressorCurve`](docs/human-documentation/src/Effects/Compressor/CompressorCurve.md)
- [`EffectProcessor`](docs/human-documentation/src/Effects/Engine/EffectProcessor.md)

## Role

The single-band feed-forward compressor with a sidechain input.

## Design reasoning

- Lookahead was left out because it would change the reported latency at runtime (2026-10-16 grilling).
- Multiband is a later effect of its own rather than a mode of this one (2026-10-16 grilling).
- The Both detector takes the larger absolute value of main and sidechain per channel, so either source can trigger it.
- An unconnected sidechain reads as silence, which the graph's zeroed input channels give for free.

## History & evolution

- Created 2026-10-17 by the effects set's Compressor plan.

## Reference

- `prepareEffect()`, `processEffect()`.
- Private: `Parameter`, the detector filters, RMS and gain state, the makeup and mix ramps.

## Source files

**Documents this file:**
- [`src/Effects/Compressor/CompressorEffect.h`](src/Effects/Compressor/CompressorEffect.h)
- [`src/Effects/Compressor/CompressorEffect.cpp`](src/Effects/Compressor/CompressorEffect.cpp)
