# CompressorGraphComponent

## Related docs

- [`CompressorCurve`](docs/human-documentation/src/Effects/Compressor/CompressorCurve.md)
- [`EffectVisualizerComponent`](docs/human-documentation/src/Effects/Canvas/EffectVisualizerComponent.md)

## Role

The compressor's transfer curve, on the face and in the window.

## Design reasoning

- The graph shows both segments of the current mode, editable in the window and display-only on the face (2026-10-16 grilling).
- One class serves both places, so the face and the window can never draw different curves.

## History & evolution

- Created 2026-10-17 by the effects set's Compressor plan.

## Reference

- The mouse handlers and the navigation sub-item overrides.
- Private: `Handle`, `handleAt()`, `setParameter()`, `currentSettings()`, `handleCentre()`.

## Source files

**Documents this file:**
- [`src/Effects/Compressor/CompressorGraphComponent.h`](src/Effects/Compressor/CompressorGraphComponent.h)
- [`src/Effects/Compressor/CompressorGraphComponent.cpp`](src/Effects/Compressor/CompressorGraphComponent.cpp)
