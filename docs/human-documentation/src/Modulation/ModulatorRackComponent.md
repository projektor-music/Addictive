# ModulatorRackComponent

## Related docs
- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/ModulatorRoster.md`](docs/human-documentation/src/Modulation/ModulatorRoster.md)
- [`docs/human-documentation/src/Modulation/ModulatorAddCardComponent.md`](docs/human-documentation/src/Modulation/ModulatorAddCardComponent.md)

## Role
The row of modulator cards inside the rack's viewport, rebuilt from the roster.

## Design reasoning
- Cards change on the order entry's watch, so a card's close button cannot destroy the card mid-click, and a preset load takes the same path.
- Each close button is rerouted, because a panel's default close deletes the panel.

## History & evolution
- 2026-10-31: replaced the editor's fixed `lfoCard`, `modWheelCard` and `envelopeCard`.

## Reference
- `resized()`, `getRequiredWidth()`, `setInset()`: the row's layout.
- `sync()`, `findCard()`: matching the roster.
- `onRosterChanged`, `onCardAdded`: what the editor hears.
- `makeCard()`, `requestRemove()`: building a card and removing one, asking first when it has assignments.

## Source files
- `src/Modulation/ModulatorRackComponent.h`
- `src/Modulation/ModulatorRackComponent.cpp`
