# ChorusEditorComponent

## Related docs

- [`ChorusVisualizerComponent`](docs/human-documentation/src/Effects/Chorus/ChorusVisualizerComponent.md)
- [`EffectUi`](docs/human-documentation/src/Effects/Canvas/EffectUi.md)

## Role

The chorus's window.

## Design reasoning

- It replaces the generic editor for the chorus, with the voice view above every knob.

## History & evolution

- Created 2026-10-17 by the effects set's Chorus plan.

## Reference

- `resized()`, `getPreferredBounds()`.
- Private: `refreshMenusFromState()`, the menus, view, knobs and labels.

## Source files

**Documents this file:**
- [`src/Effects/Chorus/ChorusEditorComponent.h`](src/Effects/Chorus/ChorusEditorComponent.h)
- [`src/Effects/Chorus/ChorusEditorComponent.cpp`](src/Effects/Chorus/ChorusEditorComponent.cpp)

Each knob is now a knob cell with a draggable value readout, and the window grew with the 80 px cells (TODO 2026-10-18).
