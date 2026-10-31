# ModulatorRoster

## Related docs
- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/ModulatorRackComponent.md`](docs/human-documentation/src/Modulation/ModulatorRackComponent.md)
- [`docs/human-documentation/src/Modulation/ModulatorAddCardComponent.md`](docs/human-documentation/src/Modulation/ModulatorAddCardComponent.md)

## Role
Which modulators the patch holds, and the one place a modulator is added or removed.

## Design reasoning
- Init is empty so a patch holds only what it needs (`docs/plugin-vision.md` §4.5 "Dynamic modulators").
- The order is a domain-state entry so a preset carries it and the audio thread can read it.
- A state with no order entry seeds LFO 1 and the wheel, because those were the modulators every older patch had.
- A dock preset drops orphaned assignments, because it replaces the dock and leaves the assignments standing.

## History & evolution
- 2026-10-31: added with the dynamic rack; the card list was fixed in the editor until then.

## Reference
- `getOrder()`, `contains()`, `countOf()`, `canAdd()`: what the patch holds.
- `add()`, `remove()`, `assignmentCount()`: the two changes and what the second would take with it.
- `dropOrphans()`, `seedLegacyOrder()`: what a load needs.
- `getOrderHandle()`, `nameOf()`, `typeOf()`: what the surfaces read.
- `ownTargets()`, `resetInstance()`, `clearAssignments()`: the private halves of add and remove.

## Source files
- `src/Modulation/ModulatorRoster.h`
- `src/Modulation/ModulatorRoster.cpp`
