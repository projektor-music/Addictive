# GenericEffectEditorComponent

## Related docs

- [`EffectUi`](docs/human-documentation/src/Effects/Canvas/EffectUi.md)

## Role

Every parameter of one effect as a knob grid, plus its mode and option menus.

## Design reasoning

- It is the window every type shows until it has a bespoke one, so every parameter is reachable from the first build.
- The option menu is rebuilt when the mode changes, because the reverb's tonalities differ per mode.

## History & evolution

- Created 2026-10-16 by the effects set's canvas plan.

## Reference

- `resized()`, `getPreferredBounds()`: six 72 x 64 cells per row under a 24 px menu row.
- Private: `refreshMenusFromState()`, `setOptionItems()`, the menus, knobs and labels.

## Source files

**Documents this file:**
- [`src/Effects/Canvas/GenericEffectEditorComponent.h`](src/Effects/Canvas/GenericEffectEditorComponent.h)
- [`src/Effects/Canvas/GenericEffectEditorComponent.cpp`](src/Effects/Canvas/GenericEffectEditorComponent.cpp)

Each knob is now a knob cell with a draggable value readout, and the rows grew from 64 to 80 px (TODO 2026-10-18).
