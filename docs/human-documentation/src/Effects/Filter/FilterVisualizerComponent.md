# FilterVisualizerComponent

## Related docs

- [`FilterEffect`](docs/human-documentation/src/Effects/Filter/FilterEffect.md)
- [`EffectVisualizerComponent`](docs/human-documentation/src/Effects/Canvas/EffectVisualizerComponent.md)

## Role

The Filter's response curve on its face and in its window.

## Design reasoning

- It sums each stage's exact magnitude from the same stage layout the processor uses.
- It draws from base values, ignoring Key Track, because there is no single note to show.

## History & evolution

- Created 2026-10-16 by the effects set's Filter plan.

## Reference

- `paintVisualization()`.

## Source files

**Documents this file:**
- [`src/Effects/Filter/FilterVisualizerComponent.h`](src/Effects/Filter/FilterVisualizerComponent.h)
- [`src/Effects/Filter/FilterVisualizerComponent.cpp`](src/Effects/Filter/FilterVisualizerComponent.cpp)

The curve includes Drive and Mix, Mix blending dry and filtered paths as complex responses, so Mix at 0 % draws flat.

The curve is clamped `overshootDb` past the frame and clipped to it, so it leaves the visualizer instead of riding its top or bottom edge (TODO 2026-10-18).
