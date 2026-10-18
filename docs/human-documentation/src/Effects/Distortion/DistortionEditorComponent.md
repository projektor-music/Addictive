# DistortionEditorComponent

## Related docs

- [`DistortionVisualizerComponent`](docs/human-documentation/src/Effects/Distortion/DistortionVisualizerComponent.md)
- [`EffectUi`](docs/human-documentation/src/Effects/Canvas/EffectUi.md)

## Role

The distortion's window.

## Design reasoning

- The mode menu groups the twelve modes in their five families as folders (2026-10-16 grilling).

## History & evolution

- Created 2026-10-17 by the effects set's Distortion plan.

## Reference

- `resized()`, `getPreferredBounds()`.
- Private: `refreshMenuFromState()`, the menu, curve, knobs and labels.

## Source files

**Documents this file:**
- [`src/Effects/Distortion/DistortionEditorComponent.h`](src/Effects/Distortion/DistortionEditorComponent.h)
- [`src/Effects/Distortion/DistortionEditorComponent.cpp`](src/Effects/Distortion/DistortionEditorComponent.cpp)

A latching DC Filter toggle sits right of the mode menu, as the EQ's band enables do (TODO 2026-10-18).

Each knob is now a knob cell with a draggable value readout, and the window grew with the 80 px cells (TODO 2026-10-18).
