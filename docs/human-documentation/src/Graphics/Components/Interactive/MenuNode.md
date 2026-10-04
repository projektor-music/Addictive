# MenuNode

## Related docs
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md) — the first consumer: the trigger that opens a list of these.
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md) — the row a leaf node becomes.
- [`docs/conventions.md`](docs/conventions.md) → "Content vs. style — keep config count low" — why this type carries no colours, sizes or keys.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §4.3 (effects add-menu), §11 R2 (Randomization subfolder), §8 S2 (Broadcast Scale) — the consumers this type exists to serve beyond presets.

## Role
A plain value type describing menu **content**: a label, a stable id, and children. It is the input the menu components consume, and the thing that makes nested menus expressible at all.

## Design reasoning

**Children alone decide leaf-vs-folder.** An entry with children is a folder; one without is a leaf. There is deliberately no separate `kind` flag or `isFolder` bool, because two sources of truth for the same fact can disagree and nothing would detect the disagreement. `isFolder()` is a query over `children`, never stored state.

**Selection is reported by stable id, not by positional index.** This is the decision that shaped the type. The menu previously took `std::vector<juce::String>` and reported `onSelect(int index)`, which cannot survive nesting: an index into *what*, once folders open and close and the visible row set changes? An id is fixed to the entry itself, so it survives folders opening, the tree being rebuilt in a different order, and rows being filtered.

**The id's meaning belongs entirely to the consumer.** The four planned consumers are heterogeneous — preset files, effect types, randomization modes, scale values — so the menu deliberately knows nothing about what an id denotes. It is an opaque string the menu hands back untouched. **This is what keeps the menu family free of preset semantics**, which matters because presets are only the first of four consumers.

**Nothing is enforced: not id uniqueness, not that a folder's id is empty.** Only the consumer knows whether its ids can repeat or what a folder's id would mean, so validation belongs there. Stated in the header so the absence reads as a decision rather than an oversight.

**`makeFlatMenu()` exists because flat is the common case.** Most menus have no nesting — the preset stub, the screenshot entries, and per [`docs/plugin-vision.md`](docs/plugin-vision.md) §4.3 the v1 effects menu ships flat with no categories. Forcing every caller to spell out node structs for three labels would be friction on the majority case, so the flat form converts to a single-level tree using each label as its own id.

**It is the one non-component header under `Components/`.** Every other file there is a `*Component.h`/`.cpp` pair. The folder-mirrors-inheritance convention governs *component classes*, so a value type does not violate it — but the placement is unprecedented, and it sits here because it is menu-family content and co-location with the components that consume it is the most discoverable home.

## History & evolution

**Created 2026-08-08, as the first step of the shared menu-system wave (Chapter 7).** That chapter was originally filed as "preset folder browsing" and turned out to be a menu-infrastructure chapter with presets as its first consumer — this type is the contract that made the rest of it expressible.

**It shipped with no consumer, deliberately.** The step that introduced it changed no behaviour: nothing included the header. Because a header nothing includes is never compiled, [`MenuNodeTests`](docs/human-documentation/src/Tests/_module.md) was written in the same commit — a syntax error would otherwise have sat undetected until the next step.

## Open questions / friction with Plugin-vision

- **Whether folders should be selectable.** Today the contract is that `onSelect` fires for leaves only and folders purely navigate. No planned consumer wants a selectable folder, but "apply to everything in this folder" is the kind of thing a preset or randomization menu could plausibly want later.
- **The keep-open flag has no consumer yet.** Nothing in the plugin sets it; the preset menu closes on select. It exists because the close logic was being rewritten for flyouts anyway, and a unit test is the only thing exercising it until a repeat-action menu needs it.
- **No ordering or sorting concept.** The tree renders in the order given. A real preset library would want alphabetical or recency ordering, which is the consumer's job today — but if every consumer ends up sorting, that is a signal it belongs here.

## Reference

- `struct MenuNode` — a value type, copied freely; no ownership semantics beyond `std::vector`'s.
- `juce::String label` — text shown on the row. Never used to identify the entry.
- `juce::String id` — the stable identifier reported on selection. Meaningful for leaves; its meaning is the consumer's.
- `std::vector<MenuNode> children` — nested entries. Empty means leaf. Arbitrary depth.
- `bool keepOpenOnSelect` — whether choosing this leaf leaves the menu open, for entries that are *actions* rather than selections. Ignored on a folder. **It lives on the node rather than on the row because a row is built from a node** — the tree is the only per-entry content the menu has.
- `bool isFolder() const` — whether this entry opens a submenu rather than being selectable. Derived from `children`, not stored.
- `const MenuNode* findLeafById(const std::vector<MenuNode>&, const juce::String&)` *(free, inline)* — depth-first search for the leaf carrying an id, or nullptr. **Folders are searched through but never returned** — an id belongs to a leaf. Returns the first match, which is where the type's lack of id-uniqueness enforcement shows.
- `std::vector<MenuNode> makeFlatMenu(const std::vector<juce::String>&)` *(free, inline)* — builds a single-level tree, each label becoming its own id.

## Source files
- [`src/Graphics/Components/Interactive/MenuNode.h`](src/Graphics/Components/Interactive/MenuNode.h) — header-only; there is no `.cpp`.


## checked (2026-10-04)

`checked` makes a leaf draw a checkbox in front of its label, so a menu entry can toggle in place.
