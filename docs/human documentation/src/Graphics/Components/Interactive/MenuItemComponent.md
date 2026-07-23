# MenuItemComponent

## Related docs
- **Source**: [`src/Graphics/Components/Interactive/MenuItemComponent.h`](../../../../../../src/Graphics/Components/Interactive/MenuItemComponent.h) / [`.cpp`](../../../../../../src/Graphics/Components/Interactive/MenuItemComponent.cpp).
- [`MenuDropdownComponent.md`](MenuDropdownComponent.md) — the owner that builds rows of this type via `ListHolder::rebuildRows()`; shares `StateColorType` keys with this config via the `PresetBrowserMenu_*` co-located naming pattern (`conventions.md` rules 7–8).
- [`_module.md`](../_module.md) — shared the hover-state/live-repaint gap, resolved 2026-07-04; **does not** share the hardcoded-font-height gap (see Design reasoning — this file already does it correctly).
- [`../../Configs/Components/MenuItemConfig.md`](../../Configs/Components/MenuItemConfig.md) — the config this component styles from.

## Role
One selectable row inside an opened `MenuDropdownComponent`'s list, styled by `MenuItemConfig` with its label and index as per-instance content.

## Design reasoning

**Font height is correctly config-driven here, unlike its sibling `MenuDropdownComponent`.** `paint()` calls `config.getTextHeight()` rather than a hardcoded literal — `MenuItemConfig` has the field, `MenuDropdownConfig` doesn't. Both files were written in the same batch (1 Jul 2026), which reinforces that the trigger's hardcoded `14.0f` (see `_module.md`) is an inconsistency rather than an intentional shortcut — the row sitting right next to it in the same feature already does this the "right" way.

**`getIndex()` is unused today, kept as groundwork for a future consumer.** `MenuDropdownComponent` currently gets a row's index by capturing it directly in the `onClick` lambda at construction (`[rowClicked, i]() { rowClicked(i); }`), not by reading `getIndex()` back off the row — so nothing calls it today. Confirmed as deliberate groundwork (e.g. for keyboard navigation or highlighting the currently-selected row by comparing against a stored index), not dead code to remove.

**No corner rounding — a divider line instead, because rows tile edge-to-edge.** `MenuItemConfig` mirrors `ButtonTextConfig`'s colour-role shape but drops rounding: `outlineWidth` is reused as a bottom divider line's thickness rather than a rounded-rect stroke, since adjacent rows in an open list sit flush against each other.

## Reference

Every member of `MenuItemComponent`, one line each:

- `MenuItemComponent(ConfigKeys::MenuItemType key, const juce::String& label, int index)` — `label`/`index` are per-instance content; sets pointing-hand cursor and click interception.
- `~MenuItemComponent() override` — empty; default member teardown.
- `std::function<void()> onClick` — fired on mouse-up; the row's index reaches the dropdown via closure capture at construction, not via `getIndex()`.
- `int getIndex() const` — unused today, see Design reasoning.
- `void mouseDown(const juce::MouseEvent& event) override` — sets `pressed = true`, repaints.
- `void mouseUp(const juce::MouseEvent& event) override` — clears `pressed`, fires `onClick`, repaints.
- `void mouseEnter(const juce::MouseEvent& event) override` — sets `hovering = true`, repaints.
- `void mouseExit(const juce::MouseEvent& event) override` — sets `hovering = false`, repaints.
- `void paint(juce::Graphics&) override` — draws background, a bottom divider line (not a rounded outline), and the label at `config.getTextHeight()` (correctly config-driven, see Design reasoning) — colours resolved fresh via `resolveColor()`, no caching.
- `void resized() override` — empty; sizing is entirely externally driven.
- `const MenuItemConfig& config` *(private)* — resolved style data.
- `juce::String label` *(private)* — the row text, per-instance content.
- `int index` *(private)* — the row's position, per-instance content.
- `bool hovering`, `pressed` *(private)* — interaction-state flags; `currentState()` derives the active `State` (`Base`/`Hover`/`Select`) from them.
- `[[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const` *(private)* — resolves a role's colour for `currentState()`, called fresh from `paint()` every call; roles are shared with `MenuDropdownConfig`'s trigger via `PresetBrowserMenu_*` keys.
