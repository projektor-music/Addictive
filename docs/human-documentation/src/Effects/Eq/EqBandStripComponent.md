# EqBandStripComponent

## Related docs

- [`EqEditorComponent`](docs/human-documentation/src/Effects/Eq/EqEditorComponent.md)

## Role

Eight columns of band controls under the EQ curve.

## Design reasoning

- Every band control has a widget here, so everything the curve does by mouse is also reachable by keyboard.
- Slope hides for non-cut types, since only cuts read it.

## History & evolution

- Created 2026-10-17 by the effects set's EQ plan.

## Reference

- `resized()`, `getPreferredHeight()`, the column constants.
- Private: `refreshFromState()`, `Column`.

## Source files

**Documents this file:**
- [`src/Effects/Eq/EqBandStripComponent.h`](src/Effects/Eq/EqBandStripComponent.h)
- [`src/Effects/Eq/EqBandStripComponent.cpp`](src/Effects/Eq/EqBandStripComponent.cpp)

Each band's Freq, Gain and Q are now knob cells with draggable value readouts, in 80 px rows (TODO 2026-10-18).
