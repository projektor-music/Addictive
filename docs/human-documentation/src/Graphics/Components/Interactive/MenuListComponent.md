# MenuListComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md) — its first client, and the class it was extracted out of.
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md) — the rows it owns.
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuNode.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuNode.md) — the content contract it will consume once the id contract lands.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §4.3, §11 R2, §8 S2 — the three consumers that cannot use a dropdown trigger, and are the reason this class exists separately.

## Role
The floating row list a menu opens: owns the rows, floats clear of clipping over the top-level component, and reports outside clicks.

## Design reasoning

**It exists because only one of four planned menu consumers uses a dropdown trigger.** Randomization and Broadcast Scale open from the preset browser's **menu button**, and the effects add-menu spawns at a **right-click point**. While this class was a private nested `ListHolder` inside [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md), none of them could reach it — so nested menus would have been built for the preset dropdown alone, which is the opposite of why the shared menu wave was started.

**It is a plain `juce::Component`, not a `BaseComponent`.** It is never laid out by a parent, never carries a margin, and positions itself in the top-level component's coordinate space — so the box model has nothing to contribute, and deriving `BaseComponent` would only add a contract it cannot honour.

**It knows nothing about who opened it.** Rows report clicks through a callback, and dismissal is reported through `onDismiss` rather than by calling back into an owner. That is what makes a second and third client possible without this class growing a notion of "trigger".

**It does not hide itself when dismissed** — it fires `onDismiss` and leaves the decision to the owner. The owner almost always has its own state to update in the same breath (the dropdown repaints its trigger), and a list that closed itself first would force every owner to react to a change that had already happened.

**The anchor is excluded from outside-click dismissal, and that exclusion is not a nicety.** Whatever opened the list normally has its own handling for the same press — a dropdown trigger's `mouseUp` toggles — so without the exclusion a click on the trigger would both dismiss the list *and* re-open it. The anchor pointer is cleared on `hide()` so it can never be dereferenced while closed.

**`showFor()` refuses when the anchor has no parent, and returns `false` rather than asserting.** A component's top-level is itself while it has no parent, so attaching the list there would put it back inside the very clipping this exists to escape. **This is a real state, not a defect**: it is what a component is in during construction, and — importantly — in a headless snapshot harness, where it blocks open-state screenshot capture unless the component under test is wrapped in a parent.

**Positioning is split between the two classes deliberately.** The owner computes *where the list should go* in its own coordinates, because only it knows what it wants to hang the list off; the list converts into top-level coordinates, because only it knows what it is floating over. Neither has to understand the other's space.

## History & evolution

**Extracted 2026-08-08 from `MenuDropdownComponent`, as step 2 of the shared menu-system wave (Chapter 7).** A pure refactor with a hard success criterion: the screenshot baselines had to be bit-identical afterwards, and were.

**`OutsideClickWatcher` moved with it**, because dismissal is a property of the floating list rather than of the trigger — the second and third clients need dismissal just as much, and would otherwise each re-implement it. Its two exclusions were reworded but not changed in substance: it now excludes *itself* and *its anchor*, where before it excluded the dropdown's list and the dropdown.

**`MenuDropdownComponent` lost its `opened` flag in the same step.** The list already knows whether it is showing, and a mirrored bool on the owner is a second source of truth that can drift. `isOpened()` now delegates.

## Open questions / friction with Plugin-vision

- **Nesting is not built yet.** This class currently renders one flat list; folder rows and flyout submenus are the next step of the chapter. The contract was written to accommodate them, but nothing exercises it.
- **Nothing opens it from a button or a right-click point yet.** Clients 2 and 3 stay hypothetical until Randomization or the effects menu lands, so the separation is designed against one real consumer and two documented ones. Same risk the vision names for deferring the `Section` interface until a second section exists.
- **It still takes `MenuDropdownConfig`**, which is the config of its *first client* rather than of itself. Harmless while the dropdown is the only opener, but a menu button opening one would be passing a dropdown's config to style a list it does not own. Likely wants its own config, or a shared list-style key, when client 2 arrives.

## Reference

- `explicit MenuListComponent(const MenuDropdownConfig&)` — resolves the row style once. Config held by reference and must outlive this object; throws if the item key was never registered.
- `~MenuListComponent() override` — hides first, so no global mouse listener and no parent pointer outlives the object.
- `void rebuildRows(const std::vector<juce::String>&, const std::function<void(int)>&)` — destroys existing rows, builds one per item, lays them out. Invalidates any pointer to a previous row.
- `int getPreferredHeight() const` — height needed for every row at its configured height; reflects the last `rebuildRows()`, not current bounds.
- `bool showFor(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea)` — floats over `anchor`'s top-level, covering an area given in `anchor`'s own coordinates. Excludes `anchor` from dismissal. **Returns false and does nothing when `anchor` has no parent.**
- `void hide()` — detaches and stops listening. Idempotent.
- `bool isShowing() const` — whether it is currently floating.
- `void updateBoundsFor(juce::Component&, juce::Rectangle<int>)` — re-positions without re-showing; no-op while hidden.
- `std::function<void()> onDismiss` — fired on a click outside both the list and its anchor. **The list does not hide itself.**
- `OutsideClickWatcher` *(private nested)* — a separate `MouseListener` rather than the list itself, because `juce::Component` already IS-A `MouseListener` and registering the list globally would make its own `mouseDown` fire for every click on screen.

## Source files
- [`src/Graphics/Components/Interactive/MenuListComponent.h`](src/Graphics/Components/Interactive/MenuListComponent.h)
- [`src/Graphics/Components/Interactive/MenuListComponent.cpp`](src/Graphics/Components/Interactive/MenuListComponent.cpp)
