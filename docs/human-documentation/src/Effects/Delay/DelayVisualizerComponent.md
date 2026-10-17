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

The x axis is the Time knob's own Milliseconds curve, so the first repeat lines up with the knob and repeats past 5 s fall off the right edge.

In Diffuse each repeat draws as a triangle whose tail reaches further the higher Diffusion is and the later the repeat, since each pass through the loop smears it again.
