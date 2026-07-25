# MenuDropdownComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — the interactive-family base the *trigger* derives from; `onClick`, the mouse handlers, `hovering`/`pressed`, `currentState()`, and `resolveColor()` are inherited. The trigger wires its `toggle()` through the inherited `onClick` rather than overriding `mouseUp`.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — shared the hover-state/live-repaint gap (resolved 2026-07-04) and shares the hardcoded-font-height gap; also another instance of the "near-identical to a button, kept separate" duplication pattern (the trigger's `paint()` is structurally the same rounded-rect + hover-cycled-text shape as `ButtonTextComponent`, left-aligned instead of centred).
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md) — the row widget `ListHolder` builds; the trigger and its rows are permanently co-located and share `StateColorType` keys via the `PresetBrowserMenu_*` naming pattern (`conventions.md` rule 8).
- [`docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md) — the config this component styles from.
- [`docs/conventions.md`](docs/conventions.md) → "Config key & naming conventions" rules 7–8 — the co-located `StateColorType` sharing this config uses between the trigger and its rows.

## Role
A click-to-open dropdown trigger showing the current selection, which opens a reparented list of [`MenuItemComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md) rows and closes on selection or an outside click.

## Design reasoning

**The open list (`ListHolder`) is reparented to `getTopLevelComponent()` while open, not left as a normal child.** This lets the list escape clipping from whatever bounded/scrollable parent the trigger itself lives in — an open dropdown needs to visually extend beyond its trigger's containing panel. `ListHolder` is owned by `MenuDropdownComponent` for its whole lifetime regardless; only its *parentage* changes on `open()`/`close()`.

**Outside-click detection uses a global mouse listener — this is now considered a candidate for replacement, not settled.** `OutsideClickWatcher` is a separate class (not `MenuDropdownComponent` itself implementing `MouseListener`, since `Component` already *is* one and reusing `this` would collide with the trigger's own local click handling) that registers via `Desktop::getInstance().addGlobalMouseListener()` and checks whether each app-wide click landed inside the trigger or list. **Open question, raised during this documentation session**: an invisible full-screen backdrop component behind the open list (closing on any click it receives) was not the original approach, but is now considered potentially preferable — particularly if it would help with future optimizations. This was the first approach that worked, not a comparison that concluded the global listener was better; revisit if/when the backdrop alternative is worth prototyping.

## Open questions / friction with Plugin-vision

- **Outside-click detection: global listener vs. backdrop component — worth prototyping the alternative.** See Design reasoning above.
- ~~**Shared the hover-state/live-repaint gap described in `_module.md`.**~~ **Resolved 2026-07-04**:
  `paint()` now calls a private `resolveColor()` helper fresh every call instead of reading cached
  `current*` members — see the module doc. `ListHolder::paint()` was already unaffected (it always
  resolved fresh).
- **Shares the hardcoded-font-height gap described in `_module.md`** (`paint()`'s `.withHeight(14.0f)` for the selected-text display).

## History & evolution

**Created 2026-07-01 as the trigger half of the dropdown/preset-browser menu system** (with `MenuItemComponent`/[`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md), all `1 Jul 2026`). The whole menu family is built on bare `juce::Component`, not `juce::PopupMenu`/`ComboBox` — per the developer (2026-07-23 grill) an assistant recommendation accepted on trust rather than a reasoned rejection of the JUCE widgets, and explicitly reversible ("if the need arises to later have them inherit from their actual component we can do that later still"). Recorded with the honest provenance rather than a back-filled rationale.

**The trigger's interaction/color plumbing moved to [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) (2026-07-05).** It originally cached resolved colors on mouse events (the stale-cache bug fixed generally 2026-07-04, `9e5666e`; `ListHolder::paint()` was always unaffected since it resolved fresh). The consolidation then lifted the flags + handlers + `resolveColor()` into the base, so the trigger now wires its `toggle()` through the inherited `onClick` rather than owning `mouseUp`. The `ListHolder`/`OutsideClickWatcher` nested helpers are unaffected by that migration — they're the dropdown's own list-hosting and outside-click machinery.

## Reference

`MenuDropdownComponent`'s own members (the trigger's interaction/color members — `onClick`, `mouseDown/Up/Enter/Exit`, `currentState()`, `resolveColor()`, `hovering`/`pressed` — are inherited from [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md); the ctor wires the inherited `onClick` to `toggle()`):

- `MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<juce::String> items, int initialSelectedIndex = 0)` — `initialSelectedIndex` defaults to 0 (not -1) so the trigger isn't blank on first paint; builds the `ListHolder`; wires the inherited `onClick` to `toggle()`.
- `~MenuDropdownComponent() override` — calls `close()` to detach `list` and stop the global listener before member destruction.
- `std::function<void(int index)> onSelect` — fired when a row is clicked.
- `void setItems(std::vector<juce::String> newItems)` — replaces `items`, clamps `selectedIndex`, rebuilds rows, resizes the open list if shown.
- `int getSelectedIndex() const` *(inline)* — returns `selectedIndex`.
- `juce::String getSelectedText() const` — returns the currently selected item's text, or empty if out of range.
- `bool isOpened() const` *(inline)* — returns `opened`.
- `void open()` — reparents `list` onto `getTopLevelComponent()`, starts the outside-click watcher.
- `void close()` — stops the watcher, detaches `list` from its parent.
- `void paint(juce::Graphics&) override` — draws background/outline/selected-text via the inherited `resolveColor()` (fresh every call, no caching), `.withHeight(14.0f)` hardcoded.
- `void resized() override` — repositions the open list if `opened`.
- `void moved() override` — repositions the open list if `opened`, so the trigger moving keeps the list aligned.
- `const MenuDropdownConfig& config` *(private)* — resolved style data.
- `std::vector<juce::String> items` *(private)* — per-instance row content.
- `int selectedIndex` *(private)* — currently displayed selection.
- `bool opened` *(private)* — whether the list is currently shown.
- `std::unique_ptr<ListHolder> list` *(private)* — owned for the component's whole lifetime; only its parentage changes on open/close.
- `OutsideClickWatcher outsideClickWatcher` *(private)* — the global-mouse-listener helper, see Design reasoning.
- `void toggle()` *(private)* — calls `open()` or `close()` depending on `opened`.
- `void selectItem(int index)` *(private)* — sets `selectedIndex`, closes the list, fires `onSelect`, repaints.
- `void updateListBounds()` *(private)* — computes and applies `list`'s screen bounds relative to the top-level component.
- `ListHolder` (private nested `Component`) — builds/owns `MenuItemComponent` rows, resolves [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md) from `config.getItemKey()`; its own members: ctor/dtor, `rebuildRows()`, `getPreferredHeight() const`, `paint()`, `resized()`, and private fields `dropdownConfig`, `itemConfig`, `rows`.
- `OutsideClickWatcher` (private nested `MouseListener`) — see Design reasoning for why it's a separate class; its own members: ctor/dtor, `start()`, `stop()`, private `mouseDown()` override, and private fields `owner`, `listening`.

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
