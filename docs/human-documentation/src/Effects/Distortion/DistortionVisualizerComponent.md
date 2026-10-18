# DistortionVisualizerComponent

## Related docs

- [`DistortionShapers`](docs/human-documentation/src/Effects/Distortion/DistortionShapers.md)
- [`EffectVisualizerComponent`](docs/human-documentation/src/Effects/Canvas/EffectVisualizerComponent.md)

## Role

The distortion's transfer curve on its face and in its window.

## Design reasoning

- It draws the static curve only, since Tape, Overdrive and Fuzz have memory a single curve cannot show.

## History & evolution

- Created 2026-10-17 by the effects set's Distortion plan.

## Reference

- `paintVisualization()`.

## Source files

**Documents this file:**
- [`src/Effects/Distortion/DistortionVisualizerComponent.h`](src/Effects/Distortion/DistortionVisualizerComponent.h)
- [`src/Effects/Distortion/DistortionVisualizerComponent.cpp`](src/Effects/Distortion/DistortionVisualizerComponent.cpp)

The curve now applies Bias before Drive, as the sound does, and blends with the input by Mix so it morphs toward the grey diagonal as Mix falls (TODO 2026-10-18).
