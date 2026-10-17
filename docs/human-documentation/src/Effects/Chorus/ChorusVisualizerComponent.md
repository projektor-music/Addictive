# ChorusVisualizerComponent

## Related docs

- [`ChorusCore`](docs/human-documentation/src/Effects/Chorus/ChorusCore.md)
- [`EffectVisualizerComponent`](docs/human-documentation/src/Effects/Canvas/EffectVisualizerComponent.md)

## Role

The chorus's voice view on its face and in its window.

## Design reasoning

- It draws from ChorusCore::voiceDelayMs(), so the view and the sound share one delay formula.

## History & evolution

- Created 2026-10-17 by the effects set's Chorus plan.

## Reference

- `paintVisualization()`.

## Source files

**Documents this file:**
- [`src/Effects/Chorus/ChorusVisualizerComponent.h`](src/Effects/Chorus/ChorusVisualizerComponent.h)
- [`src/Effects/Chorus/ChorusVisualizerComponent.cpp`](src/Effects/Chorus/ChorusVisualizerComponent.cpp)

The y range is the plotted delays' own minimum to maximum, padded 10 % each side and never under 0.5 ms, so the traces fill the plot.
