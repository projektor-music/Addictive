# ReverbEditorComponent

## Related docs

- [`ReverbVisualizerComponent`](docs/human-documentation/src/Effects/Reverb/ReverbVisualizerComponent.md)
- [`EffectUi`](docs/human-documentation/src/Effects/Canvas/EffectUi.md)

## Role

The reverb's window.

## Design reasoning

- Sections Global, Early, Late and Ducking group the twenty parameters (2026-10-16 grilling).
- Changing mode resets the tonality to the first, since each mode's list differs.

## History & evolution

- Created 2026-10-17 by the effects set's Reverb plan.

## Reference

- `resized()`, `getPreferredBounds()`.
- Private: `refreshFromState()`, the menus, view, section titles, knobs and labels.

## Source files

**Documents this file:**
- [`src/Effects/Reverb/ReverbEditorComponent.h`](src/Effects/Reverb/ReverbEditorComponent.h)
- [`src/Effects/Reverb/ReverbEditorComponent.cpp`](src/Effects/Reverb/ReverbEditorComponent.cpp)
