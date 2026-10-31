# ModulatorAddCardComponent

## Related docs
- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/ModulatorRoster.md`](docs/human-documentation/src/Modulation/ModulatorRoster.md)
- [`docs/human-documentation/src/Modulation/ModulatorRackComponent.md`](docs/human-documentation/src/Modulation/ModulatorRackComponent.md)

## Role
The rack's last card: a painted "+" square that opens the list of modulator types.

## Design reasoning
- It takes the insert slot's dummy and picker keys, because it is that same pattern on another surface.

## History & evolution
- 2026-10-31: added with the dynamic rack.

## Reference
- `onAdded`: what add() returned.
- `paint()`, `mouseUp()`, `activate()`: drawing and opening.
- `openMenu()`, `getSquareBounds()`: the menu and where it hangs.

## Source files
- `src/Modulation/ModulatorAddCardComponent.h`
- `src/Modulation/ModulatorAddCardComponent.cpp`
