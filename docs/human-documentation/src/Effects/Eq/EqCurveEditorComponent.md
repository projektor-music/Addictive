# EqCurveEditorComponent

## Related docs

- [`EqVisualizerComponent`](docs/human-documentation/src/Effects/Eq/EqVisualizerComponent.md)
- [`EqEditorComponent`](docs/human-documentation/src/Effects/Eq/EqEditorComponent.md)

## Role

The EQ window's draggable curve.

## Design reasoning

- Band editing lives only in the window, as a draggable curve over the band strip (2026-10-16 grilling).
- Enabled bands are navigation sub-items, so the keyboard reaches every dot as it reaches a graph's handles.

## History & evolution

- Created 2026-10-17 by the effects set's EQ plan.

## Reference

- The mouse handlers and the navigation sub-item overrides.
- Private: `bandAt()`, the axis mappings, `showBandMenu()`, `setParameter()`, `setDragGestures()`.

## Source files

**Documents this file:**
- [`src/Effects/Eq/EqCurveEditorComponent.h`](src/Effects/Eq/EqCurveEditorComponent.h)
- [`src/Effects/Eq/EqCurveEditorComponent.cpp`](src/Effects/Eq/EqCurveEditorComponent.cpp)
