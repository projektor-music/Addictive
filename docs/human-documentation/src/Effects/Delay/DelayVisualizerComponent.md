# DelayVisualizerComponent

## Related docs

- [`DelayCore`](docs/human-documentation/src/Effects/Delay/DelayCore.md)
- [`EffectVisualizerComponent`](docs/human-documentation/src/Effects/Canvas/EffectVisualizerComponent.md)

## Role

The delay's repeat timeline on its face and in its window.

## Design reasoning

- It draws from DelayCore::repeatLevels() and repeatTimes(), so the timeline follows the routing the sound uses.

## History & evolution

- Created 2026-10-17 by the effects set's Delay plan.

## Reference

- `paintVisualization()`.

## Source files

**Documents this file:**
- [`src/Effects/Delay/DelayVisualizerComponent.h`](src/Effects/Delay/DelayVisualizerComponent.h)
- [`src/Effects/Delay/DelayVisualizerComponent.cpp`](src/Effects/Delay/DelayVisualizerComponent.cpp)
