# MenuStepperComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/Units/MenuStepperConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/MenuStepperConfig.md) — the config this component is styled from.

## Role
A dropdown with a back and a forward arrow before it, stepping through the dropdown's leaves in order; every effect editor's mode and option menus.

## Design reasoning

The arrows sit before the dropdown, the preset browser's arrangement, because switching modes meant opening a menu every time where the preset browser already steps with arrows.

Stepping walks the menu's leaves in order through any folders and wraps at both ends.

Outside Multi the chorus Voices stepper is disabled and drawn at 40 % opacity, since only Multi reads it.

## Reference

- `MenuStepperComponent(key, nodes, selectedId)` — builds both arrows and the dropdown.
- `onSelect` — fired with the new leaf's id when the dropdown picks one or an arrow steps.
- `setNodes()`, `setSelectedId()`, `getSelectedId()` — forwarded to the dropdown.
- `step(direction)` — steps one leaf, wrapping, and fires `onSelect`.
- `steppedId(nodes, currentId, direction)` — the pure stepping rule the tests pin.

The back arrow now sits left of the dropdown and the forward arrow right of it, instead of both on its left (TODO 2026-10-18).
