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

The picture is one full-width impulse response, early reflections as accent ticks over a dense grey tail, which is the developer's own colour split.

The axis spans 0 to 30 s, skewed so 2 s sits at mid-width like the Decay knob's centre, and Gated and Reverse draw through the same picture because tailLevel() already returns their tap envelope.

The tail ticks draw in `tailColour()` instead of `textColour()`, a darker grey (TODO 2026-10-18).
