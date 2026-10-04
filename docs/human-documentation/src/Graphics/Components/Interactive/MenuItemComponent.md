# MenuItemComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — the interactive-family base this derives from; `onClick`, the mouse handlers, `hovering`/`pressed`, `currentState()`, and `resolveColor()` are inherited from there.
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md) — the owner that builds rows of this type via `ListHolder::rebuildRows()`; shares `StateColorType` keys with this config via the `PresetBrowserMenu_*` co-located naming pattern (`conventions.md` rules 7–8).
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — shared the hover-state/live-repaint gap, resolved 2026-07-04; **does not** share the hardcoded-font-height gap (see Design reasoning — this file already does it correctly).
- [`docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md) — the config this component styles from.

## Role
One selectable row inside an opened [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md)'s list, styled by [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md) with its label and index as per-instance content.

## Design reasoning

**Font height was correctly config-driven here first, and this file is why the sibling was fixed.** `paint()` calls `config.getTextHeight()` rather than a hardcoded literal — `MenuItemConfig` has the field, [`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md) doesn't. Both files were written in the same batch (1 Jul 2026), which is what established the trigger's hardcoded `14.0f` as an inconsistency rather than an intentional shortcut — the row sitting right next to it in the same feature already did it the "right" way. **Resolved 2026-07-26:** `MenuDropdownConfig` gained its own `textHeight`, generalized outward from this config and `TextLabelStaticConfig`.

**`getIndex()` is unused today, kept as groundwork for a future consumer.** `MenuDropdownComponent` currently gets a row's index by capturing it directly in the `onClick` lambda at construction (`[rowClicked, i]() { rowClicked(i); }`), not by reading `getIndex()` back off the row — so nothing calls it today. Confirmed as deliberate groundwork (e.g. for keyboard navigation or highlighting the currently-selected row by comparing against a stored index), not dead code to remove.

**No corner rounding — a divider line instead, because rows tile edge-to-edge.** `MenuItemConfig` mirrors [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)'s colour-role shape but drops rounding: `outlineWidth` is reused as a bottom divider line's thickness rather than a rounded-rect stroke, since adjacent rows in an open list sit flush against each other.

## History & evolution

**Created 2026-07-01 as part of the dropdown/preset-browser menu system**, in the same batch as `MenuDropdownComponent` and `MenuItemConfig` (all stamped `1 Jul 2026`). It has always been a bare-`Component` widget rather than a `juce::PopupMenu` row — that "build custom from bare `Component`" call for the menu family was, per the developer (2026-07-23 grill), an assistant recommendation accepted on trust (the developer hadn't read JUCE's `PopupMenu`/`ComboBox`), explicitly reversible later if wrapping the real JUCE components proves better. See [`docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md).

**Its interaction/color bookkeeping moved to [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) in the 2026-07-05 consolidation.** Originally it carried its own mouse handlers + `resolveColor()`; those were confirmed identical across the four interactive widgets and lifted into the base, so this class now owns only its row-specific `paint()`, `getIndex()`, and content fields.

## Reference

`MenuItemComponent`'s own members (interaction/color members — `onClick`, `mouseDown/Up/Enter/Exit`, `currentState()`, `resolveColor()`, `hovering`/`pressed` — are inherited from [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) and documented there; the inherited `onClick` is how a clicked row reaches the dropdown, via a closure captured at construction, not via `getIndex()`; the inherited `resolveColor()` shares `PresetBrowserMenu_*` roles with `MenuDropdownConfig`'s trigger):

- `MenuItemComponent(ConfigKeys::MenuItemType key, const juce::String& label, int index)` — `label`/`index` are per-instance content; sets pointing-hand cursor and click interception.
- `int getIndex() const` *(inline)* — unused today, see Design reasoning (groundwork for a future consumer).
- `void paint(juce::Graphics&) override` — draws background, a bottom divider line (not a rounded outline), and the label at `config.getTextHeight()` (correctly config-driven, see Design reasoning) — colours resolved fresh via the inherited `resolveColor()`.
- `void resized() override` — empty; sizing is entirely externally driven.
- `const MenuItemConfig& config` *(private)* — resolved style data.
- `juce::String label` *(private)* — the row text, per-instance content.
- `int index` *(private)* — the row's position, per-instance content.

## Source files

**Documents this file:**
- [`src/Graphics/Components/Interactive/MenuItemComponent.h`](src/Graphics/Components/Interactive/MenuItemComponent.h)
- [`src/Graphics/Components/Interactive/MenuItemComponent.cpp`](src/Graphics/Components/Interactive/MenuItemComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/BaseInteractiveComponent.cpp`](src/Graphics/Components/BaseInteractiveComponent.cpp)
- [`src/Graphics/Configs/Components/ButtonTextConfig.h`](src/Graphics/Configs/Components/ButtonTextConfig.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.cpp`](src/Graphics/Components/Interactive/MenuDropdownComponent.cpp)
- [`src/Graphics/Configs/Components/MenuDropdownConfig.h`](src/Graphics/Configs/Components/MenuDropdownConfig.h)
- [`src/Graphics/Configs/Components/MenuItemConfig.h`](src/Graphics/Configs/Components/MenuItemConfig.h)

## Keyboard highlight (2026-10-04)

`setKeyboardHighlighted()` marks the row the arrow keys have reached, and `currentState()` reports Hover for it whenever the pointer reports nothing, so a keyboard highlight looks exactly like a pointer hover.


## Checkbox (2026-10-04)

A row built with a checkbox state draws a square of its text height at its left, filled while ticked.
