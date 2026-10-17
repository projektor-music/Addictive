# ReverbEffect

## Related docs

- [`ReverbCore`](docs/human-documentation/src/Effects/Reverb/ReverbCore.md)
- [`EffectProcessor`](docs/human-documentation/src/Effects/Engine/EffectProcessor.md)

## Role

The reverb processor.

## Design reasoning

- Mode and tonality are domain state, set-and-forget like every discrete choice (2026-10-16 grilling).

## History & evolution

- Created 2026-10-17 by the effects set's Reverb plan.

## Reference

- `settingsFrom()`, `prepareEffect()`, `processEffect()`.

## Source files

**Documents this file:**
- [`src/Effects/Reverb/ReverbEffect.h`](src/Effects/Reverb/ReverbEffect.h)
- [`src/Effects/Reverb/ReverbEffect.cpp`](src/Effects/Reverb/ReverbEffect.cpp)
