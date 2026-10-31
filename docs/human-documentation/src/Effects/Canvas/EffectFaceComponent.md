# EffectFaceComponent

## Related docs

- [`EffectsCanvasComponent`](docs/human-documentation/src/Effects/Canvas/EffectsCanvasComponent.md)
- [`EffectVisualizerComponent`](docs/human-documentation/src/Effects/Canvas/EffectVisualizerComponent.md)
- [Effect face](docs/glossary.md#effect-face)

## Role

One effect instance on the canvas.

## Design reasoning

- A face is laid out once at its fixed size and the canvas scales it with a transform, so no face is re-laid-out per zoom step.
- One face size for every type, with the face knobs in a 2×2 grid (developer's decision, 2026-10-16).
- The header close is rewired to remove the effect, because the panel's own close would delete the face.
- Header drags are routed to the canvas only when they begin on the strip itself, so a press on a header button stays that button's.
- Nodes are inset by their radius so the whole circle stays inside the face's bounds.

## History & evolution

- Created 2026-10-16 by the effects set's canvas plan.

## Reference

- `getNodeCentre()`, `nodeAt()`: where a node is and which node a point hits.
- `setSelected()`, `isSelected()`: the selection outline.
- `onHeaderMouseDown`, `onHeaderMouseDrag`, `onHeaderMouseUp`, `onRemoveRequested`, `onOpenWindowRequested`: the canvas's hooks.
- Private: `refreshFromState()`, `isEndpoint()`, `isHeaderEvent()`, `findHeaderCloseButton()`, the bypass toggle, Visualizer, knobs and labels.

## Source files

**Documents this file:**
- [`src/Effects/Canvas/EffectFaceComponent.h`](src/Effects/Canvas/EffectFaceComponent.h)
- [`src/Effects/Canvas/EffectFaceComponent.cpp`](src/Effects/Canvas/EffectFaceComponent.cpp)
- [`src/Effects/Canvas/EffectFaceConfig.h`](src/Effects/Canvas/EffectFaceConfig.h)

Nodes sit outside the face, `nodeGap` clear of its edge, so they no longer crowd the knobs.

Inputs and outputs draw in two greys and the hovered node in the accent, and the connected-node colour is gone, because the developer asked for exactly two greys plus hover.

Audio In and Audio Out are their header's title block alone, its width measured from the title rather than authored, with their node at the vertical centre.

Bypass is a square latching power button, still modulatable, and its width is the header's height rather than an authored number.

Endpoint cards share the widest of the nine titles, because sizing from each title made Audio In 1 the narrowest card.
