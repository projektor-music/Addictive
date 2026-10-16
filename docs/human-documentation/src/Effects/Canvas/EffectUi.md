# EffectUi

## Related docs

- [`EffectVisualizerComponent`](docs/human-documentation/src/Effects/Canvas/EffectVisualizerComponent.md)
- [`GenericEffectEditorComponent`](docs/human-documentation/src/Effects/Canvas/GenericEffectEditorComponent.md)

## Role

What the effects surfaces know about each type without an instance.

## Design reasoning

- Mode and option labels live in one table, so the face title and the editor menus can never disagree.
- Every knob anchors to the generic `effectParameter` entry until its type's own manual chapter exists.
- The Visualizer and editor factories return the placeholder and the generic editor until a type has its own.

## History & evolution

- Created 2026-10-16 by the effects set's canvas plan.

## Reference

- `createVisualizer()`, `createEditor()`: the per-type factories.
- `modeLabels()`, `optionTitle()`, `optionLabels()`, `optionValueForIndex()`, `indexForOptionValue()`: the label tables.
- `manualAnchor()`, `hasOwnManual()`: each knob's manual entry.

## Source files

**Documents this file:**
- [`src/Effects/Canvas/EffectUi.h`](src/Effects/Canvas/EffectUi.h)
- [`src/Effects/Canvas/EffectUi.cpp`](src/Effects/Canvas/EffectUi.cpp)
