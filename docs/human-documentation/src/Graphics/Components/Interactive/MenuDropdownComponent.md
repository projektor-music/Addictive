# MenuDropdownComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — the interactive-family base the *trigger* derives from; `onClick`, the mouse handlers, `hovering`/`pressed`, `currentState()`, and `resolveColor()` are inherited. The trigger wires its `toggle()` through the inherited `onClick` rather than overriding `mouseUp`.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — shared the hover-state/live-repaint gap (resolved 2026-07-04) and shares the hardcoded-font-height gap; also another instance of the "near-identical to a button, kept separate" duplication pattern (the trigger's `paint()` is structurally the same rounded-rect + hover-cycled-text shape as `ButtonTextComponent`, left-aligned instead of centred).
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md) — the row widget the list builds; the trigger and its rows are permanently co-located and share `StateColorType` keys via the `PresetBrowserMenu_*` naming pattern (`conventions.md` rule 8).
- [`docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md) — the config this component styles from.
- [`docs/conventions.md`](docs/conventions.md) → "Config key & naming conventions" rules 7–8 — the co-located `StateColorType` sharing this config uses between the trigger and its rows.

## Role
A click-to-open dropdown trigger showing the current selection, which opens a reparented list of [`MenuItemComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md) rows and closes on selection or an outside click.

## Design reasoning

**The open list is reparented to `getTopLevelComponent()` while open, not left as a normal child.** This lets the list escape clipping from whatever bounded/scrollable parent the trigger itself lives in — an open dropdown needs to visually extend beyond its trigger's containing panel. **Since 2026-08-08 the reparenting is done by [`MenuListComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md) itself, not by this class**: the trigger says *where* the list goes in its own coordinates, and the list converts and floats. It is owned by this component for its whole lifetime regardless; only its parentage changes.

**Outside-click detection uses a global mouse listener — this is now considered a candidate for replacement, not settled.** `OutsideClickWatcher` **moved to `MenuListComponent` on 2026-08-08**, because dismissal is a property of the floating list rather than of the trigger — the menu-button and right-click clients need it just as much. The list reports the click through `onDismiss` and this class decides to close, since closing also has to repaint the trigger.

## History & evolution

**Created 2026-07-01 as the trigger half of the dropdown/preset-browser menu system** (with `MenuItemComponent`/[`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md), all `1 Jul 2026`). The whole menu family is built on bare `juce::Component`, not `juce::PopupMenu`/`ComboBox` — per the developer (2026-07-23 grill) an assistant recommendation accepted on trust rather than a reasoned rejection of the JUCE widgets, and explicitly reversible ("if the need arises to later have them inherit from their actual component we can do that later still"). Recorded with the honest provenance rather than a back-filled rationale.

**The trigger's interaction/color plumbing moved to [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) (2026-07-05).** It originally cached resolved colors on mouse events (the stale-cache bug fixed generally 2026-07-04, `9e5666e`; `ListHolder::paint()` was always unaffected since it resolved fresh). The consolidation then lifted the flags + handlers + `resolveColor()` into the base, so the trigger now wires its `toggle()` through the inherited `onClick` rather than owning `mouseUp`. The `ListHolder`/`OutsideClickWatcher` nested helpers were unaffected by that migration — they were the dropdown's own list-hosting and outside-click machinery, and both left this class in the 2026-08-08 extraction (see [`MenuListComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md)).

## Open questions / friction with Plugin-vision

- **Outside-click detection: global listener vs. backdrop component — worth prototyping the alternative.** See Design reasoning above.
- **The hardcoded-font-height gap described in `_module.md` is closed here (2026-07-26).** `paint()`'s selected-text display reads `config.getTextHeight()` off `MenuDropdownConfig` — deliberately its own field rather than the rows' `MenuItemConfig::textHeight`, so trigger and rows stay independently authorable.

## Reference

Only `MenuDropdownComponent`'s **own** members are listed. The trigger's interaction and colour members — `onClick`, `mouseDown/Up/Enter/Exit`, `currentState()`, `resolveColor()`, `hovering`, `pressed` — are inherited from [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) and documented there.

**Lifecycle**
- `MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<juce::String> items, int initialSelectedIndex = 0)` — `initialSelectedIndex` defaults to 0 rather than −1, so the trigger isn't blank on first paint. Builds the [`MenuListComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md), wires its `onDismiss` to `close()`, and wires the inherited `onClick` to `toggle()`.
- `~MenuDropdownComponent() override` — calls `close()` before member destruction, so `onDismiss` cannot fire into a half-destroyed dropdown. The list's own destructor does the detaching and stops the listener.

**Public interface**
- `std::function<void(int index)> onSelect` — fired when a row is clicked.
- `void setItems(std::vector<juce::String> newItems)` — replaces `items`, clamps `selectedIndex`, rebuilds rows, and resizes the open list if shown.
- `int getSelectedIndex() const` *(inline)*
- `juce::String getSelectedText() const` — the selected item's text, or empty if out of range.
- `bool isOpened() const` — delegates to the list, so there is no flag to keep in sync.
- `void open()` — asks the list to float beneath the trigger. **No-op if the trigger has no parent**, since the list refuses to float in that case.
- `void close()` — hides the list and repaints the trigger.

**JUCE overrides**
- `void paint(juce::Graphics&) override` — draws background, outline and selected text via the inherited `resolveColor()`, fresh every call. Font height comes from `config.getTextHeight()`. Everything is drawn inside `getBorderBounds()` rather than `getLocalBounds()`, so the [margin](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) band stays empty; `fillAll()` specifically cannot be used, since it would flood the margin too.
- `getMarginKey() const override` — forwards `config.getMarginKey()`, which is what makes the border box differ from the local bounds at all.
- `void resized() override` — repositions the open list if it is showing.
- `void moved() override` — same, so the trigger moving keeps the list aligned.

**Private helpers**
- `void toggle()` — calls `open()` or `close()` depending on `isOpened()`.
- `void selectItem(int index)` — sets `selectedIndex`, closes the list, fires `onSelect`, repaints.
- `juce::Rectangle<int> listAreaInLocalSpace() const` — the list's rectangle in this trigger's own coordinates, hung off `getBorderBounds()` rather than `getLocalBounds()`, so the list lines up with the visible trigger rather than with the margin band around it.
- `void updateListBounds()` — hands that rectangle to the list, which converts it. No-op while closed.

**Private fields**
- `const MenuDropdownConfig& config` — resolved style data.
- `std::vector<juce::String> items` — per-instance row content.
- `int selectedIndex` — currently displayed selection.
- `std::unique_ptr<MenuListComponent> list` — owned for the component's whole lifetime; only its parentage changes on open/close. **There is no `opened` flag** — the list already knows whether it is showing, and a mirrored bool would be a second source of truth that can drift, so `isOpened()` delegates.

**Nested helper classes**

## Source files

**Documents this file:**
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.cpp`](src/Graphics/Components/Interactive/MenuDropdownComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/BaseInteractiveComponent.cpp`](src/Graphics/Components/BaseInteractiveComponent.cpp)
- [`src/Graphics/Configs/Components/MenuDropdownConfig.h`](src/Graphics/Configs/Components/MenuDropdownConfig.h)
- [`src/Graphics/Components/Interactive/MenuItemComponent.h`](src/Graphics/Components/Interactive/MenuItemComponent.h)
- [`src/Graphics/Components/Interactive/MenuItemComponent.cpp`](src/Graphics/Components/Interactive/MenuItemComponent.cpp)
- [`src/Graphics/Configs/Components/MenuItemConfig.h`](src/Graphics/Configs/Components/MenuItemConfig.h)
