# NodePopupComponent

## Related docs

- [`EffectsCanvasComponent`](docs/human-documentation/src/Effects/Canvas/EffectsCanvasComponent.md)
- [Node popup](docs/glossary.md#node-popup)

## Role

The cables on one node, each with this end's gain, mute, solo and delete.

## Design reasoning

- The popup stays open while a modulator is armed, so its controls stay droppable modulation targets.
- Rows are rebuilt only when the node's cables change, so a knob being dragged is never rebuilt under the pointer.

## History & evolution

- Created 2026-10-16 by the effects set's canvas plan.

## Reference

- `getPreferredHeight()`, `getPreferredWidth()`, `getNode()`, `isOutputNode()`.
- Private: `Row`, `rebuildRows()`, the rows and the empty label.

## Source files

**Documents this file:**
- [`src/Effects/Canvas/NodePopupComponent.h`](src/Effects/Canvas/NodePopupComponent.h)
- [`src/Effects/Canvas/NodePopupComponent.cpp`](src/Effects/Canvas/NodePopupComponent.cpp)
- [`src/Effects/Canvas/NodePopupConfig.h`](src/Effects/Canvas/NodePopupConfig.h)

The popup has no empty state: it never opens on a cable-less node, and it asks its owner to close it when its last cable goes.

A press on a cable gain pins the popup, because the developer wanted a drag that leaves the popup to keep it open and only a click outside to close it.
