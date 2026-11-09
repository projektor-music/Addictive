# ModulationBarComponent

## Related docs

- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/ModulationChipComponent.md`](docs/human-documentation/src/Modulation/ModulationChipComponent.md)
- [`docs/human-documentation/src/Modulation/ModulationUiState.md`](docs/human-documentation/src/Modulation/ModulationUiState.md)
- [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md)
- [`docs/human-documentation/src/PluginEditor.md`](docs/human-documentation/src/PluginEditor.md)
- [`docs/glossary.md#armed-modulator`](docs/glossary.md#armed-modulator)

## Role

The assignment bar: one
[`ModulationChipComponent`](docs/human-documentation/src/Modulation/ModulationChipComponent.md) per
modulator, tiled left to right across the strip the modulator dock reserves at its top.

## Design reasoning

**It is always present, and that is what it is for.** Arming is the plugin's one way into the assign
gesture, so the handle that arms cannot be behind a mode, a menu or a tab. The 28px strip it occupies
was reserved and left empty when the dock was first laid out, precisely so that nothing below it
would shift on the day the bar arrived — which is what happened: occupying it changed no other
number.

**The chip list comes from
[`ModulationUiState`](docs/human-documentation/src/Modulation/ModulationUiState.md), not from the
router.** The router holds sources by frozen slot id and has no name or colour for one; both are
interface facts. Adding a modulator therefore adds a chip with no change in this file.

**It is built once and never rebuilt**, because the source list is static for a build. There is no
point at which a chip appears or disappears, so there is no rebuild path to get wrong — a
deliberately temporary simplicity, noted below.

**The chip WIDTH lives on this config rather than on the chip's own.** A chip's width is a property
of the row it tiles, not of the chip; putting it on the chip would give the bar a geometry it could
not change without restyling the chip itself. The chip's HEIGHT is the chip's, since that is what
has to fit the strip.

**Each chip is placed through `layoutRow()` even though each has its own slot.** That call is the one
place the editor-wide downscale step is applied, and a child positioned with `setBounds()` silently
opts out of `GlobalScaleManager` with nothing to report it. The gap is taken off the row between
calls rather than passed to `layoutRow()`, which has no gap parameter.

**It is a child of the modulator PANEL, not of the rack.** The strip sits above the rack, and a bar
inside the rack would scroll away with the cards the moment the rack learns to scroll.

## History & evolution

Created 2026-09-13, as chapter 5 of the modulation plan set's fifth plan — filling a strip that had
been reserved and drawn into by nothing since the dock was built.

The only shape that changed between the plan and the code is the chip width's home, described above
and recorded in the plan's Status.

## Open questions / friction with Plugin-vision

**This is the compact half of the vision's two-tier modulator strip, built before the strip.** The
second tier — a rack that scrolls horizontally, with cards created and removed at runtime — does not
exist, and when it does this bar becomes its grab-bar rather than a standalone row: the chip list
becomes live, and a chip gains a drag that reorders.

**A chip click deliberately does not scroll or focus the rack.** Whether arming a modulator should
bring its card into view is a user setting whose default the developer has not settled, and nothing
scrolls yet to make the choice visible either way.

## Reference

Exhaustive.

**Public:**

- `ModulationBarComponent(key, state)` — builds one chip per listed modulator.
- `~ModulationBarComponent()` — defaulted; each chip drops its own listener.
- `resized()` — tiles the chips at the config's width and gap.
- `getPaddingKey()` — forwarded from the config.
- `getChipCount()` — how many chips the bar holds.
- `getRequiredWidth()` — the width the chips occupy, gaps included, derived from the config so it
  answers before the first layout pass.

**Private:**

- `config` — held by reference, so a later style edit is tracked rather than snapshotted.
- `chips` — one per listed modulator, in the state's own order.

## Square bar, centred chips (2026-10-24)

- 2026-10-24: the bar's corners went square and each chip is centred in its slot, because the developer wanted only the chips to read as cards.

## Source files

**Documents this file:**

- [`src/Modulation/ModulationBarComponent.h`](src/Modulation/ModulationBarComponent.h)
- [`src/Modulation/ModulationBarComponent.cpp`](src/Modulation/ModulationBarComponent.cpp)

**Related — source for files this doc refers to:**

- [`src/Modulation/ModulationBarConfig.h`](src/Modulation/ModulationBarConfig.h)
- [`src/Modulation/ModulationChipComponent.h`](src/Modulation/ModulationChipComponent.h)
- [`src/Modulation/ModulationUiState.h`](src/Modulation/ModulationUiState.h)
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Tests/UnitTests/EditorLayoutTests.cpp`](src/Tests/UnitTests/EditorLayoutTests.cpp)

Since 2026-10-18 a rounded background bar fills the padded row, 4 px below the strip's top and 4 px above its bottom (2026-10-17 question round).

Each chip's bottom edge rises 3 px while its top stays, so the bar shows below every chip and in the gaps (TODO 2026-10-17, later testing).

## 2026-10-31: the bar follows the roster

- Chips rebuild from the present list and scroll sideways, since 18 chips at 84 px exceed the dock.

Chips are placed by hand rather than through `layoutRow()`, because the bar's height never scales and the row scrolls instead of shrinking.

- 2026-11-09: the developer removed the editor-wide downscale because shrunk controls were too small to use and the ladder cost more than a smaller window is worth, so 1300×720 is now the default and minimum size; rejected: keeping the 0.5–1.0 ladder.
