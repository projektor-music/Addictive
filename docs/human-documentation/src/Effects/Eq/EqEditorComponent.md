# EqEditorComponent

## Related docs

- [`EqCurveEditorComponent`](docs/human-documentation/src/Effects/Eq/EqCurveEditorComponent.md)
- [`EqBandStripComponent`](docs/human-documentation/src/Effects/Eq/EqBandStripComponent.md)
- [`EffectUi`](docs/human-documentation/src/Effects/Canvas/EffectUi.md)

## Role

The EQ's window.

## Design reasoning

- It replaces the generic editor for the EQ, with the curve over a strip of the same width so each column sits under its band's region.

## History & evolution

- Created 2026-10-17 by the effects set's EQ plan.

## Reference

- `resized()`, `getPreferredBounds()`.

## Source files

**Documents this file:**
- [`src/Effects/Eq/EqEditorComponent.h`](src/Effects/Eq/EqEditorComponent.h)
- [`src/Effects/Eq/EqEditorComponent.cpp`](src/Effects/Eq/EqEditorComponent.cpp)

Output and Gain Scale are now knob cells with draggable value readouts (TODO 2026-10-18).
