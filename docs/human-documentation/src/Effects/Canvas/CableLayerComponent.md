# CableLayerComponent

## Related docs

- [`EffectsCanvasComponent`](docs/human-documentation/src/Effects/Canvas/EffectsCanvasComponent.md)

## Role

Paints every cable, the cable being dragged, the marquee and the toast.

## Design reasoning

- It sits behind every face and never takes the mouse, so cables never steal a click from a control.
- It computes the silenced set with the engine's own rule, so what is drawn dim is what is silent.

## History & evolution

- Created 2026-10-16 by the effects set's canvas plan.

## Reference

- `paint()`, `setPendingCable()`.
- Private: `cablePath()`, `isSilenced()`.

## Source files

**Documents this file:**
- [`src/Effects/Canvas/CableLayerComponent.h`](src/Effects/Canvas/CableLayerComponent.h)
- [`src/Effects/Canvas/CableLayerComponent.cpp`](src/Effects/Canvas/CableLayerComponent.cpp)

The cable under the pointer draws in the delete-highlight colour while Alt is held, so the Alt+click target is visible before the click.

The layer paints every node and the keyboard's rings, because a face cannot paint outside its own bounds.
