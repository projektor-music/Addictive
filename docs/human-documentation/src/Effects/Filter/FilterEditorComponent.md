# FilterEditorComponent

## Related docs

- [`FilterVisualizerComponent`](docs/human-documentation/src/Effects/Filter/FilterVisualizerComponent.md)
- [`EffectUi`](docs/human-documentation/src/Effects/Canvas/EffectUi.md)

## Role

The Filter's window: Type and Slope menus, the response view and all eight knobs.

## Design reasoning

- It replaces the generic editor for the Filter, so its response is visible while every knob is in reach.

## History & evolution

- Created 2026-10-16 by the effects set's Filter plan.

## Reference

- `resized()`, `getPreferredBounds()`.
- Private: `refreshMenusFromState()`, the menus, response view, knobs and labels.

## Source files

**Documents this file:**
- [`src/Effects/Filter/FilterEditorComponent.h`](src/Effects/Filter/FilterEditorComponent.h)
- [`src/Effects/Filter/FilterEditorComponent.cpp`](src/Effects/Filter/FilterEditorComponent.cpp)

The slope menu now lists only the slopes the selected type offers, each node's id its frozen FilterSlope number (TODO 2026-10-18).
