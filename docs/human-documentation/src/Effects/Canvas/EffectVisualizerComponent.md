# EffectVisualizerComponent

## Related docs

- [`EffectFaceComponent`](docs/human-documentation/src/Effects/Canvas/EffectFaceComponent.md)
- [`EffectUi`](docs/human-documentation/src/Effects/Canvas/EffectUi.md)

## Role

An effect face's parameter-driven picture, framed the same way for every type.

## Design reasoning

- It repaints at 15 Hz from the watcher's tick, because parameters have no version counter to watch.
- The frame is final and each type draws only inside it, so every face looks consistent.

## History & evolution

- Created 2026-10-16 by the effects set's canvas plan.

## Reference

- `paint()`: the frame, then `paintVisualization()`.
- `baseValue()`, `traceColour()`, `gridColour()`, `textColour()`: what a derived picture reads.
- `PlaceholderVisualizerComponent`: the type's name, centred and dim.

## Source files

**Documents this file:**
- [`src/Effects/Canvas/EffectVisualizerComponent.h`](src/Effects/Canvas/EffectVisualizerComponent.h)
- [`src/Effects/Canvas/EffectVisualizerComponent.cpp`](src/Effects/Canvas/EffectVisualizerComponent.cpp)

`tailColour()` reads the face config's new `visualizerTailKey`, a darker grey than the text, for the reverb tail (TODO 2026-10-18).
