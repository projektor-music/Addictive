# ModulationChipComponent

## Related docs

- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/ModulationBarComponent.md`](docs/human-documentation/src/Modulation/ModulationBarComponent.md)
- [`docs/human-documentation/src/Modulation/ModulationUiState.md`](docs/human-documentation/src/Modulation/ModulationUiState.md)
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md)
- [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md)
- [`docs/conventions.md`](docs/conventions.md)
- [`docs/glossary.md#armed-modulator`](docs/glossary.md#armed-modulator)
- [`docs/glossary.md#type-accent`](docs/glossary.md#type-accent)

## Role

One modulator's grab handle on the assignment bar: its name, drawn in its own
[type accent](docs/glossary.md#type-accent), pressed to arm it.

## Design reasoning

**A title-only card, deliberately.** The full modulator card lives in the rack; this is the thing you
press to arm, and anything more on it would be a second place to edit the same modulator. It is the
compact face the two-tier strip is specified around, built before the strip exists.

**Its config carries no fill colour, and that is the point.** A chip is filled with its modulator's
own accent, resolved from
[`ModulationUiState`](docs/human-documentation/src/Modulation/ModulationUiState.md) rather than from
a key — which is exactly why ONE chip style serves every modulator. Giving the config a colour field
would have meant one style per modulator, and the accent then held in two places.

**Armed and at-rest are two OPACITIES of the same accent, not two colour roles.** Arming is the same
modulator turned up rather than a different one, and two roles would have made it read as a different
colour. Hover adds to whichever applies rather than replacing it — the same correction
[`ButtonTextComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md)
already carries, where a hover colour used to hide that a latched button was on for as long as the
pointer was over it.

**Clicking calls `arm()`, which toggles.** There is deliberately no branch here on whether this chip
is the armed one: one control is both the way in and the way out, so a user who armed the wrong
modulator presses the same thing again rather than hunting for an exit.

**`currentState()` reports press and armed only, never hover** — the documented departure
`BaseInteractiveComponent` names, for the same reason that component allows it: armed is a resting
state a hover colour would contradict, and hover is applied as an opacity instead.

**It listens to the state rather than being pushed to.** Arming ANY chip changes what THIS one draws,
since at most one is armed — so a chip that only repainted on its own click would leave the previously
armed one still looking armed.

## History & evolution

Created 2026-09-13, as chapter 5 of the modulation plan set's fifth plan, alongside the bar that
tiles it.

Nothing has been revised. The name is resolved once at construction because a modulator's name is a
fact about its type and cannot change while a chip exists.

## Open questions / friction with Plugin-vision

**A chip is not draggable and has no menu.** In the vision's two-tier strip a chip is where a
modulator is reordered and removed; neither exists yet, and neither is designed.

**A chip click deliberately does not scroll or focus the rack** — see the bar's own doc for why that
is a settled non-decision rather than a gap.

## Reference

Exhaustive.

**Public:**

- `ModulationChipComponent(key, state, source)` — resolves the config, the name and the accent.
- `~ModulationChipComponent()` — deregisters this chip's listener.
- `getSource()` — which modulator this chip stands for.
- `paint(g)` — the accent fill at the state's opacity, its outline at full, then the label.
- `getMarginKey()`, `getFixedWidth()`, `getFixedHeight()` — forwarded from the config.

**Protected:**

- `clicked()` — arms, which toggles.
- `currentState()` — Select while pressed or armed; never Hover.

**Private:**

- `modulationFocusChanged()` — repaints, since arming any chip changes what this one draws.
- `config` — held by reference, so a later style edit is tracked rather than snapshotted.
- `state`, `source`, `name`.

## Centred 14px chips (2026-10-24)

- 2026-10-24: chips are 14px tall with no margin, centred 2px clear of the bar's outline, because the developer found them pushed against the top.

## Source files

**Documents this file:**

- [`src/Modulation/ModulationChipComponent.h`](src/Modulation/ModulationChipComponent.h)
- [`src/Modulation/ModulationChipComponent.cpp`](src/Modulation/ModulationChipComponent.cpp)

**Related — source for files this doc refers to:**

- [`src/Modulation/ModulationChipConfig.h`](src/Modulation/ModulationChipConfig.h)
- [`src/Modulation/ModulationBarComponent.h`](src/Modulation/ModulationBarComponent.h)
- [`src/Modulation/ModulationUiState.h`](src/Modulation/ModulationUiState.h)
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Tests/UnitTests/ModulationGestureTests.cpp`](src/Tests/UnitTests/ModulationGestureTests.cpp)

## The right-click menu

The developer asked for a chip's right-click to remove all of its modulator's assignments or a specific one; a right-click never arms.

## Keyboard navigation (2026-10-04)

- A chip is a leaf: Enter arms it as a click does, and Alt+Enter opens its assignment menu as a right click does.
- A screen reader sees a toggle button that is on while the chip's modulator is armed.

## Chip drag onto a strip (2026-10-24)

2026-10-24: a chip drags onto a Mod Matrix strip to add its modulator at zero depth, as the developer settled for adding from the tab.

**Remove menu per copy (2026-10-29).** Each remove entry carries its target and occurrence, and is numbered " #n" only when the modulator has more than one copy on that target.
