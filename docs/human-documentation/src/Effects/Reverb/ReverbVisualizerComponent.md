# ReverbVisualizerComponent

## Related docs

- [`ReverbCore`](docs/human-documentation/src/Effects/Reverb/ReverbCore.md)
- [`EffectVisualizerComponent`](docs/human-documentation/src/Effects/Canvas/EffectVisualizerComponent.md)

## Role

The reverb's reflections and tail on its face and in its window.

## Design reasoning

- It draws from ReverbCore::erTap() and tailLevel(), so a tonality's two-slope shape shows as it sounds.

## History & evolution

- Created 2026-10-17 by the effects set's Reverb plan.

## Reference

- `paintVisualization()`.

## Source files

**Documents this file:**
- [`src/Effects/Reverb/ReverbVisualizerComponent.h`](src/Effects/Reverb/ReverbVisualizerComponent.h)
- [`src/Effects/Reverb/ReverbVisualizerComponent.cpp`](src/Effects/Reverb/ReverbVisualizerComponent.cpp)
