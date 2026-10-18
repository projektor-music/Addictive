# CompressorEditorComponent

## Related docs

- [`CompressorGraphComponent`](docs/human-documentation/src/Effects/Compressor/CompressorGraphComponent.md)
- [`EffectUi`](docs/human-documentation/src/Effects/Canvas/EffectUi.md)

## Role

The compressor's window.

## Design reasoning

- It replaces the generic editor for the compressor, so the editable graph sits beside every knob.

## History & evolution

- Created 2026-10-17 by the effects set's Compressor plan.

## Reference

- `resized()`, `getPreferredBounds()`.
- Private: `refreshMenusFromState()`, the menus, graph, knobs and labels.

## Source files

**Documents this file:**
- [`src/Effects/Compressor/CompressorEditorComponent.h`](src/Effects/Compressor/CompressorEditorComponent.h)
- [`src/Effects/Compressor/CompressorEditorComponent.cpp`](src/Effects/Compressor/CompressorEditorComponent.cpp)

Each knob is now a knob cell with a draggable value readout, and the window's height takes the taller of the graph and the knob grid (TODO 2026-10-18).
