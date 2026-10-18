# EqVisualizerComponent

## Related docs

- [`EqCurveEditorComponent`](docs/human-documentation/src/Effects/Eq/EqCurveEditorComponent.md)
- [`EffectVisualizerComponent`](docs/human-documentation/src/Effects/Canvas/EffectVisualizerComponent.md)

## Role

The EQ's summed response on its face, drawn by the window's curve too.

## Design reasoning

- The face shows the curve and the two global knobs only; a face-knob focus model editing the selected band from the face was rejected, the developer choosing band editing only in the window (2026-10-16 grilling).
- paintCurve() and dotCentre() are static so the window's curve draws and hit-tests exactly what the face shows.

## History & evolution

- Created 2026-10-17 by the effects set's EQ plan.

## Reference

- `paintCurve()`, `bandSettings()`, `isBandEnabled()`, `dotCentre()`, `hasGain()`, the axis constants.

## Source files

**Documents this file:**
- [`src/Effects/Eq/EqVisualizerComponent.h`](src/Effects/Eq/EqVisualizerComponent.h)
- [`src/Effects/Eq/EqVisualizerComponent.cpp`](src/Effects/Eq/EqVisualizerComponent.cpp)

The face shows the curve alone, because dots that cannot be dragged there only clutter it; the pop-out curve editor keeps them.

The curve is built with `curveYFor()`, which clamps at four times `rangeDb`, and clipped to the frame, so it leaves the visualizer instead of riding its edge; the band dots keep `yFor()` (TODO 2026-10-18).
