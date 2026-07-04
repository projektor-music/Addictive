# MenuDropdownComponent

## Related docs
- **Source**: [`src/Graphics/Components/MenuDropdownComponent.h`](../../../../../src/Graphics/Components/MenuDropdownComponent.h) / [`.cpp`](../../../../../src/Graphics/Components/MenuDropdownComponent.cpp).
- [`_module.md`](_module.md) — shares the hover-state/live-repaint gap and the hardcoded-font-height gap; also another instance of the "near-identical to a button, kept separate" duplication pattern (the trigger's `paint()` is structurally the same rounded-rect + hover-cycled-text shape as `ButtonTextComponent`, left-aligned instead of centred).
- [`MenuItemComponent.md`](MenuItemComponent.md) — the row widget `ListHolder` builds; the trigger and its rows are permanently co-located and share `StateColorType` keys via the `PresetBrowserMenu_*` naming pattern (`conventions.md` rule 8).
- [`../Configs/Components/MenuDropdownConfig.md`](../Configs/Components/MenuDropdownConfig.md) — the config this component styles from.
- [`docs/conventions.md`](../../../../conventions.md) → "Config key & naming conventions" rules 7–8 — the co-located `StateColorType` sharing this config uses between the trigger and its rows.

## Role
A click-to-open dropdown trigger showing the current selection, which opens a reparented list of `MenuItemComponent` rows and closes on selection or an outside click.

## Design reasoning

**The open list (`ListHolder`) is reparented to `getTopLevelComponent()` while open, not left as a normal child.** This lets the list escape clipping from whatever bounded/scrollable parent the trigger itself lives in — an open dropdown needs to visually extend beyond its trigger's containing panel. `ListHolder` is owned by `MenuDropdownComponent` for its whole lifetime regardless; only its *parentage* changes on `open()`/`close()`.

**Outside-click detection uses a global mouse listener — this is now considered a candidate for replacement, not settled.** `OutsideClickWatcher` is a separate class (not `MenuDropdownComponent` itself implementing `MouseListener`, since `Component` already *is* one and reusing `this` would collide with the trigger's own local click handling) that registers via `Desktop::getInstance().addGlobalMouseListener()` and checks whether each app-wide click landed inside the trigger or list. **Open question, raised during this documentation session**: an invisible full-screen backdrop component behind the open list (closing on any click it receives) was not the original approach, but is now considered potentially preferable — particularly if it would help with future optimizations. This was the first approach that worked, not a comparison that concluded the global listener was better; revisit if/when the backdrop alternative is worth prototyping.

## Open questions / friction with Plugin-vision

- **Outside-click detection: global listener vs. backdrop component — worth prototyping the alternative.** See Design reasoning above.
- **Shares the hover-state/live-repaint gap described in `_module.md`.**
- **Shares the hardcoded-font-height gap described in `_module.md`** (`paint()`'s `.withHeight(14.0f)` for the selected-text display).

## Reference

Every member of `MenuDropdownComponent`, one line each:

- `MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<juce::String> items, int initialSelectedIndex = 0)` — `initialSelectedIndex` defaults to 0 (not -1) so the trigger isn't blank on first paint; builds the `ListHolder`.
- `~MenuDropdownComponent() override` — calls `close()` to detach `list` and stop the global listener before member destruction.
- `std::function<void(int index)> onSelect` — fired when a row is clicked.
- `void setItems(std::vector<juce::String> newItems)` — replaces `items`, clamps `selectedIndex`, rebuilds rows, resizes the open list if shown.
- `int getSelectedIndex() const` — returns `selectedIndex`.
- `juce::String getSelectedText() const` — returns the currently selected item's text, or empty if out of range.
- `bool isOpened() const` — returns `opened`.
- `void open()` — reparents `list` onto `getTopLevelComponent()`, starts the outside-click watcher.
- `void close()` — stops the watcher, detaches `list` from its parent.
- `void mouseDown(const juce::MouseEvent& event) override` — sets all three cached colours to `.getSelect()`, repaints.
- `void mouseUp(const juce::MouseEvent& event) override` — sets colours to `.getHover()`/`.getBase()`, calls `toggle()`, repaints.
- `void mouseEnter(const juce::MouseEvent& event) override` — sets `hovering = true`, colours to `.getHover()`, repaints.
- `void mouseExit(const juce::MouseEvent& event) override` — sets `hovering = false`, colours to `.getBase()`, repaints.
- `void paint(juce::Graphics&) override` — draws background/outline/selected-text from the cached `current*` members, `.withHeight(14.0f)` hardcoded.
- `void resized() override` — repositions the open list if `opened`.
- `void moved() override` — repositions the open list if `opened`, so the trigger moving keeps the list aligned.
- `const MenuDropdownConfig& config` *(private)* — resolved style data.
- `std::vector<juce::String> items` *(private)* — per-instance row content.
- `int selectedIndex` *(private)* — currently displayed selection.
- `bool opened` *(private)* — whether the list is currently shown.
- `juce::Colour currentBackground`, `currentOutline`, `currentText` *(private)* — cached resolved colours, see Open questions.
- `bool hovering` *(private)* — tracks mouse-enter/exit state.
- `std::unique_ptr<ListHolder> list` *(private)* — owned for the component's whole lifetime; only its parentage changes on open/close.
- `OutsideClickWatcher outsideClickWatcher` *(private)* — the global-mouse-listener helper, see Design reasoning.
- `void toggle()` *(private)* — calls `open()` or `close()` depending on `opened`.
- `void selectItem(int index)` *(private)* — sets `selectedIndex`, closes the list, fires `onSelect`, repaints.
- `void updateListBounds()` *(private)* — computes and applies `list`'s screen bounds relative to the top-level component.
- `ListHolder` (private nested `Component`) — builds/owns `MenuItemComponent` rows, resolves `MenuItemConfig` from `config.getItemKey()`; its own members: ctor/dtor, `rebuildRows()`, `getPreferredHeight() const`, `paint()`, `resized()`, and private fields `dropdownConfig`, `itemConfig`, `rows`.
- `OutsideClickWatcher` (private nested `MouseListener`) — see Design reasoning for why it's a separate class; its own members: ctor/dtor, `start()`, `stop()`, private `mouseDown()` override, and private fields `owner`, `listening`.
