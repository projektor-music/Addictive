# MenuFolderComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md) — its sibling row type, and the class it shares a config with.
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md) — the list that will build these rows.
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuNode.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuNode.md) — a node with children becomes one of these.
- [`docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md) — the config it styles from, shared with item rows.
- [`docs/conventions.md`](docs/conventions.md) → "Config key & naming conventions" rules 7–8 — the co-location rule this sharing rests on.

## Role
A row that opens a submenu rather than being selectable: a menu item plus a trailing caret.

## Design reasoning

**It shares `MenuItemConfig` outright, not just the colour keys.** Folder rows and item rows are permanently co-located — they tile in the same list, adjacent to each other — so they must agree on background, divider, font, text height, row height and padding, or the list looks broken. Sharing the whole config makes that agreement **structural**: there is no second set of values that could be edited independently and drift. The plan called for sharing the `PresetBrowserMenu_*` `StateColorType` keys; sharing the config satisfies that and closes the same gap for every non-colour field too.

**The caret is reserved out of the content box before the label is drawn**, so a long label ellipsizes against the caret rather than running underneath it. Its width is the resolved text height, which keeps the glyph square and scaling with the row — one less number to author, and one that cannot fall out of step with the font.

**⚠ The background, divider and label drawing is duplicated from `MenuItemComponent`, deliberately.** The two are siblings under `BaseInteractiveComponent` rather than one deriving the other, because the folder-mirrors-inheritance convention places concrete components in a family subfolder named after their **base class** — it has no place for a two-level hierarchy inside `Interactive/`, and making a folder row derive a concrete item row would break that scheme. **The cost is real and worth stating: a change to row styling has to be made in both files, and nothing detects the drift.** The mitigation is the screenshot baseline below, which would show the two diverging. **Extract a shared base the moment a third row type appears** — at two, the duplication is cheaper than the structure.

**A row stays ignorant of its list.** It reports clicks through the inherited `onClick` and exposes `getIndex()`; deciding that a click means "open a submenu" is the list's job. Same contract `MenuItemComponent` already follows, which is what lets one list hold both kinds without either knowing about the other.

## History & evolution

**Created 2026-08-08 as step 3 of the shared menu-system wave (Chapter 7).** The vision had named `MenuFolderComponent` since the effects add-menu design, defining it as "a folder row that opens a submenu" — that definition is what settled it as a *row* rather than a panel, and so as a sibling of `MenuItemComponent` rather than of the list.

**It shipped with a screenshot baseline and no runtime consumer.** Nothing builds a folder row until the list learns to nest, so the baseline is the only thing exercising it — and is deliberately the guard against the duplicated paint above drifting from its sibling.

**Its screenshot entry had to be renamed before it worked.** It was first registered under the keyName `PresetBrowserMenuItem`, matching the config key it styles from — but `ScreenshotTestRunner::approve()` matches on **keyName alone**, so two entries sharing one name are indistinguishable to it and the wrong baseline was approved. Renamed to `PresetBrowserMenuFolder`. The baseline *files* never collided, since they are stored per component type; only approval did.

## Open questions / friction with Plugin-vision

- **The caret glyph codepoint is duplicated.** `0xE13A` is declared here and again in `PresetBrowserComponent.cpp` for the forward button. Icon codepoints have no common home, so every user declares its own and a glyph change means finding all of them. Worth a shared icon-constant header once a third user appears.
- **No hover affordance distinguishes a folder from an item** beyond the caret. Both use the same three-state colour model, so a user learns "caret means submenu" purely from the glyph. Fine for a small menu; worth revisiting if folders become common.
- **`getIndex()` still indexes a flat list**, matching `MenuItemComponent`. Once the list consumes `MenuNode` and reports selection by id, a folder row's index is only meaningful within its own level — the id contract step has to decide whether folders keep an index at all.

## Reference

- `MenuFolderComponent(ConfigKeys::MenuItemType key, const juce::String& label, int index)` — resolves the config, takes the row's label and position. Config held by reference for this object's lifetime; throws if `key` was never registered. Sets a pointing-hand cursor.
- `int getIndex() const` — this row's position in its list's node list, as passed in.
- `void paint(juce::Graphics&) override` — background and divider on `getBorderBounds()`, label and caret inside `getContentBounds()` with the caret reserved from the right.
- `void resized() override` — empty; the row has no children to lay out.
- `getPaddingKey() const override` — forwards `config.getPaddingKey()`, which insets both the label and the caret.
- `const MenuItemConfig& config` *(private)* — shared with `MenuItemComponent`, deliberately.
- `juce::String label`, `int index` *(private)* — this row's own content.

## Source files
- [`src/Graphics/Components/Interactive/MenuFolderComponent.h`](src/Graphics/Components/Interactive/MenuFolderComponent.h)
- [`src/Graphics/Components/Interactive/MenuFolderComponent.cpp`](src/Graphics/Components/Interactive/MenuFolderComponent.cpp)

## Keyboard navigation (2026-10-04)

- A folder row shows its keyboard highlight exactly as a leaf row does, so the highlight never vanishes on a folder.
