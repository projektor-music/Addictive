# DelayEditorComponent

## Related docs

- [`DelayVisualizerComponent`](docs/human-documentation/src/Effects/Delay/DelayVisualizerComponent.md)
- [`EffectUi`](docs/human-documentation/src/Effects/Canvas/EffectUi.md)

## Role

The delay's window.

## Design reasoning

- The Time knobs print through their mode cell, so they read in the selected unit with nothing extra here.

## History & evolution

- Created 2026-10-17 by the effects set's Delay plan.

## Reference

- `resized()`, `getPreferredBounds()`.
- Private: `refreshMenusFromState()`, the menus, timeline, knobs and labels.

## Time labels follow the time mode (2026-10-24)

- 2026-10-24: a time-mode change repaints the knob cells, because the developer saw the Time fields keep the old mode's text until touched.

## Source files

**Documents this file:**
- [`src/Effects/Delay/DelayEditorComponent.h`](src/Effects/Delay/DelayEditorComponent.h)
- [`src/Effects/Delay/DelayEditorComponent.cpp`](src/Effects/Delay/DelayEditorComponent.cpp)

Each knob is now a knob cell with a draggable value readout, and the window grew with the 80 px cells (TODO 2026-10-18).
