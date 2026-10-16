# CanvasKeyboardController

## Related docs

- [`EffectsCanvasComponent`](docs/human-documentation/src/Effects/Canvas/EffectsCanvasComponent.md)
- [`EffectFaceComponent`](docs/human-documentation/src/Effects/Canvas/EffectFaceComponent.md)
- [Node select](docs/glossary.md#node-select)

## Role

The canvas's keyboard modes: effect select, node select, an armed cable, and choosing its target input.

## Design reasoning

- The canvas keys are Ctrl+N, Ctrl+L, Ctrl+E and Delete, because plain letters belong to the QWERTY note input (developer, 2026-10-16).
- Plain arrows stay with the navigation grammar in effect select and while armed, so moving between effects needs no new keys.
- Arming a target attaches at once when exactly one input is valid, and otherwise runs node select once more over the valid inputs.
- Keyboard multi-select is not built; the keyboard works on one effect at a time (developer, 2026-10-16).
- It has no test file of its own, because the unit-test cap is reached; the developer checks it by hand.

## History & evolution

- Created 2026-10-16 by the effects set's canvas keyboard plan.

## Reference

- `State`, `keyPressed()`, `cancel()`, `getState()`, `getHighlightedNode()`, `getArmedSource()`, `onChanged`: the public surface.
- Private: `nodesOf()`, `validInputsOf()`, `attach()`, `setState()`, `stepCycle()`, `chooseTarget()`, `removeFocused()`, the state, highlight, armed source and cycle.

## Source files

**Documents this file:**
- [`src/Effects/Canvas/CanvasKeyboardController.h`](src/Effects/Canvas/CanvasKeyboardController.h)
- [`src/Effects/Canvas/CanvasKeyboardController.cpp`](src/Effects/Canvas/CanvasKeyboardController.cpp)
