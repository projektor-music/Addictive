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

**Outside-click detection uses a global mouse listener — this is now considered a candidate for replacement, not settled.** `OutsideClickWatcher` is a separate class (not `MenuDropdownComponent` itself implementing `MouseListener`, since `Component` already *is* one and reusing `this` would collide with the trigger's own local click handling) that registers via `Desktop::getInstance().addGlobalMouseListener()` and checks whether each app-wide click landed inside the trigger or list. **The alternative is an open question, not a rejected option**: an invisible full-screen backdrop component behind the open list, closing on any click it receives, is considered potentially preferable — particularly if it would help with future optimizations. The global listener was the first approach that worked, not the winner of a comparison; revisit if the backdrop is worth prototyping.

## History & evolution

**Created 2026-07-01 as the trigger half of the dropdown/preset-browser menu system** (with `MenuItemComponent`/[`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md), all `1 Jul 2026`). The whole menu family is built on bare `juce::Component`, not `juce::PopupMenu`/`ComboBox` — per the developer (2026-07-23 grill) an assistant recommendation accepted on trust rather than a reasoned rejection of the JUCE widgets, and explicitly reversible ("if the need arises to later have them inherit from their actual component we can do that later still"). Recorded with the honest provenance rather than a back-filled rationale.

**The trigger's interaction/color plumbing moved to [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) (2026-07-05).** It originally cached resolved colors on mouse events (the stale-cache bug fixed generally 2026-07-04, `9e5666e`; `ListHolder::paint()` was always unaffected since it resolved fresh). The consolidation then lifted the flags + handlers + `resolveColor()` into the base, so the trigger now wires its `toggle()` through the inherited `onClick` rather than owning `mouseUp`. The `ListHolder`/`OutsideClickWatcher` nested helpers are unaffected by that migration — they're the dropdown's own list-hosting and outside-click machinery.

## Open questions / friction with Plugin-vision

- **Outside-click detection: global listener vs. backdrop component — worth prototyping the alternative.** See Design reasoning above.
- **The hardcoded-font-height gap described in `_module.md` is closed here (2026-07-26).** `paint()`'s selected-text display reads `config.getTextHeight()` off `MenuDropdownConfig` — deliberately its own field rather than the rows' `MenuItemConfig::textHeight`, so trigger and rows stay independently authorable.

## Reference

Only `MenuDropdownComponent`'s **own** members are listed. The trigger's interaction and colour members — `onClick`, `mouseDown/Up/Enter/Exit`, `currentState()`, `resolveColor()`, `hovering`, `pressed` — are inherited from [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) and documented there.

**Lifecycle**
- `MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<juce::String> items, int initialSelectedIndex = 0)` — `initialSelectedIndex` defaults to 0 rather than −1, so the trigger isn't blank on first paint. Builds the `ListHolder` and wires the inherited `onClick` to `toggle()`.
- `~MenuDropdownComponent() override` — calls `close()` to detach `list` and stop the global listener before member destruction.

**Public interface**
- `std::function<void(int index)> onSelect` — fired when a row is clicked.
- `void setItems(std::vector<juce::String> newItems)` — replaces `items`, clamps `selectedIndex`, rebuilds rows, and resizes the open list if shown.
- `int getSelectedIndex() const` *(inline)*
- `juce::String getSelectedText() const` — the selected item's text, or empty if out of range.
- `bool isOpened() const` *(inline)*
- `void open()` — reparents `list` onto `getTopLevelComponent()` and starts the outside-click watcher.
- `void close()` — stops the watcher and detaches `list` from its parent.

**JUCE overrides**
- `void paint(juce::Graphics&) override` — draws background, outline and selected text via the inherited `resolveColor()`, fresh every call. Font height comes from `config.getTextHeight()`. Everything is drawn inside `getBorderBounds()` rather than `getLocalBounds()`, so the [margin](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) band stays empty; `fillAll()` specifically cannot be used, since it would flood the margin too.
- `getMarginKey() const override` — forwards `config.getMarginKey()`, which is what makes the border box differ from the local bounds at all.
- `void resized() override` — repositions the open list if `opened`.
- `void moved() override` — same, so the trigger moving keeps the list aligned.

**Private helpers**
- `void toggle()` — calls `open()` or `close()` depending on `opened`.
- `void selectItem(int index)` — sets `selectedIndex`, closes the list, fires `onSelect`, repaints.
- `void updateListBounds()` — computes and applies `list`'s bounds relative to the top-level component. Hung off `getBorderBounds()`, not the local bounds, so the opened list lines up with the *visible* trigger rather than with the margin band around it — otherwise it would sit wider and lower than what the user actually clicked.

**Private fields**
- `const MenuDropdownConfig& config` — resolved style data.
- `std::vector<juce::String> items` — per-instance row content.
- `int selectedIndex` — currently displayed selection.
- `bool opened` — whether the list is currently shown.
- `std::unique_ptr<ListHolder> list` — owned for the component's whole lifetime; only its parentage changes on open/close.
- `OutsideClickWatcher outsideClickWatcher` — the global-mouse-listener helper (see Design reasoning).

**Nested helper classes**
- `ListHolder` *(private nested `Component`)* — builds and owns the `MenuItemComponent` rows, resolving [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md) from `config.getItemKey()`. Members: ctor, `rebuildRows()`, `getPreferredHeight() const`, `paint()`, `resized()`, and private fields `dropdownConfig`, `itemConfig`, `rows`. Its empty destructor was removed 2026-08-08 — note this is the *nested helper*, not the outer class, whose destructor does real work and stays.
- `OutsideClickWatcher` *(private nested `MouseListener`)* — why it is a separate class is covered in Design reasoning. Members: ctor/dtor, `start()`, `stop()`, a private `mouseDown()` override, and private fields `owner`, `listening`.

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
