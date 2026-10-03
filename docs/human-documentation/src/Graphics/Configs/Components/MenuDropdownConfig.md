# MenuDropdownConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md) — the component this styles; the outside-click-detection open question and hover-state/live-repaint gap live there.
- [`docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md) — shares `StateColorType` keys with this config via the `PresetBrowserMenu_*` co-located naming pattern (`conventions.md` rules 7–8); the dropdown trigger and its rows are permanently co-located by design.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](docs/conventions.md) → "Standardized behavioral config fields" — this config's missing font-size field is tracked under the same convention as the button/label configs.

## Role
Visual style data for [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md)'s trigger and its opened list panel: colours (shared with [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md) where co-located), the row style key, font, and outline geometry reused for both the trigger's rounded border and the list panel's square one.

## Design reasoning

**Gained its own `textHeight` on 2026-07-26 — deliberately its own, not the rows'.** `MenuDropdownComponent::paint()` previously hardcoded `.withHeight(14.0f)` while its own row type `MenuItemConfig` had and correctly used `textHeight`; notable specifically because the trigger and its rows were built in the same commit (see `MenuItemComponent.md`). The fix gives the trigger a separate field rather than reading the rows' — the two are permanently co-located and share colour keys, but their text sizes are independent authorial choices, and collapsing them would remove a distinction the design wants.

**`outlineWidth`/`outlineRounding` are deliberately reused for two different visual shapes.** The same two fields size both the trigger's rounded-rect border and the opened list panel's square border (list panel is drawn without rounding "to keep it visually simple," per this config's own doc comment) — one pair of fields serving two related-but-distinct render paths, rather than four separate fields.

**`minColumnWidth`/`maxColumnWidth` are required constructor arguments, not defaulted (2026-09-03).**
They bound the width one column of the opened list may size itself to. Making them required is the
point: the bug they exist for was a menu that inherited its width from somewhere else without anyone
deciding, so adding a menu now has to state its own bounds rather than picking one up silently. The
developer's answered fork chose content measurement clamped by config over two alternatives — a bare
floor (a label longer than the floor still ellipsizes, so the bug returns the first time a view gets a
long name) and a caller-supplied width (the anchor width *was* a caller-supplied width, and that is
exactly what broke).

**The anchor's width survives as a floor underneath the clamp, which the plan did not call for.** The
two callers want opposite things: [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md)
passes its own full width and its list is expected to line up with the visible trigger, while
[`WaveformDisplayComponent`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md)
passes an 18px icon button. Ignoring the anchor outright would have fixed the second and broken the
first, since a dropdown's trigger flexes and no config constant can stand in for its width. The floor
sits *outside* the min/max clamp on purpose — a trigger wider than `maxColumnWidth` still gets a list
that matches it.

## History & evolution

**`textOffset` became `PresetBrowserMenuDropdown_Padding` on 2026-08-07**, completing this config's box-model conversion. It already had a `marginKey` from the preset-browser proof; the trigger's text inset was still a plain `int` of 6 applied as `border.withTrimmedLeft(textOffset)`. `paint()` now draws into `getContentBounds()`, so the trigger reads **both** bands through the standard accessors — margin outside the border, padding inside it — and is the first component in the codebase to do so.

**It converted in the same pass as [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md)'s identical field.** The rollout's scoping had listed only `MenuItemConfig`; a tree-wide grep found `textOffset` on three configs, and converting one would have left a shared field name meaning two different things — the divergence `conventions.md`'s standardized-field rule exists to prevent, and the one that had already bitten `textHeight` three days earlier.

**[`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md) kept its own `textOffset`**, because there the number is both a rectangle's X and a term in a width sum rather than purely an inset — the same name, a different concept.

**The fourth `StateColorConfig`-motivating config, sharing colours with its own rows.** Like the button configs and `MenuItemConfig`, `MenuDropdownConfig` carried the 9-field colour duplication that motivated [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) (see its History). Its trigger's background/outline/text keys are shared with [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md) via the `PresetBrowserMenu_*` co-location rule — the two are permanently co-located because this dropdown owns and builds its rows ([`docs/human-documentation/src/Graphics/Configs/ConfigKeys.md`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md)'s History covers how that rule was settled).

**Was the odd one out on font size until 2026-07-26**, notable because the *row* type built alongside it never shared the gap: `MenuDropdownComponent::paint()` hardcoded `.withHeight(14.0f)` while `MenuItemConfig`, built in the same commit, had and correctly used `textHeight` (see Design reasoning). Closed in the four-config standardization pass, generalizing outward from `MenuItemConfig` and `TextLabelStaticConfig`. The bare-`Component`-vs-`juce::ComboBox`/`PopupMenu` choice here is the same AI-delegated, reversible decision as the buttons' (see [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)'s History).

## Reference

Every member of `MenuDropdownConfig`, one line each, grouped by role.

**Constructor**
- `MenuDropdownConfig(itemKey, backgroundKey, outlineKey, textKey, font, textHeight, outlineWidth, outlineRounding, listBackgroundKey, listOutlineKey, maxColumns, minColumnWidth, maxColumnWidth, fixedWidth = std::nullopt, fixedHeight = std::nullopt, marginKey = std::nullopt, paddingKey = std::nullopt)` — constructs the value object. The three column fields are required rather than defaulted, so a new menu has to decide its own grid and width.

**Getters**
- `getItemKey() const` — returns `itemKey`, the `MenuItemType` every row is built from.
- `getBackgroundKey() const` — returns `backgroundKey`; shared with `MenuItemConfig` via `PresetBrowserMenu_*` keys.
- `getOutlineKey() const` — returns `outlineKey`; shared with `MenuItemConfig` via `PresetBrowserMenu_*` keys.
- `getTextKey() const` — returns `textKey`; shared with `MenuItemConfig` via `PresetBrowserMenu_*` keys.
- `getFont() const` — returns `font`, the selected-text typeface.
- `getTextHeight() const` — returns `textHeight`, the trigger text's rendered pixel height; `14`. Separate from the rows' `MenuItemConfig::textHeight` (see Design reasoning).
- `getOutlineWidth() const` — returns `outlineWidth`; reused for both the trigger's rounded border and the list panel's square border.
- `getOutlineRounding() const` — returns `outlineRounding`; only the trigger uses rounding.
- `getPaddingKey() const` — returns `paddingKey` (`std::optional<ConfigKeys::EdgeType>`); `PresetBrowserMenuDropdown_Padding`, whose left edge insets the selected text. Replaced a `textOffset` int on 2026-08-07 — see History.
- `getMaxColumns() const` — returns `maxColumns`, how many columns an open list wraps into before it scrolls instead. Six for the preset browser, one for the waveform display.
- `getMinColumnWidth() const` — returns `minColumnWidth`, the pixel floor for one column whatever its labels measure. Keeps a menu of very short labels from rendering as a sliver.
- `getMaxColumnWidth() const` — returns `maxColumnWidth`, the ceiling. A label longer than this still ellipsizes; the ceiling stops one long entry dragging the whole list across the window.
- `getListBackgroundKey() const` — returns `listBackgroundKey`; no `MenuItemConfig` equivalent, this config's own key.
- `getListOutlineKey() const` — returns `listOutlineKey`; no `MenuItemConfig` equivalent, this config's own key.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `getMarginKey() const` — returns `marginKey`, the [`EdgeConfig`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) key for the band outside this element's border, or `std::nullopt`. Added 2026-07-30 with the preset browser's box-model conversion; the component forwards it via `BaseComponent::getMarginKey()` and paints inside `getBorderBounds()`. (This line used to end "there is deliberately no `paddingKey`"; one arrived a week later — see the `getPaddingKey()` entry above and History.)

**Private members**
- `itemKey` — the `MenuItemType` key for rows.
- `backgroundKey`, `outlineKey`, `textKey` — `StateColorType` roles, shared with `MenuItemConfig`.
- `font` — the selected-text typeface.
- `textHeight` — the trigger text's rendered pixel height.
- `outlineWidth`, `outlineRounding` — border geometry floats.
- `paddingKey` — `std::optional<ConfigKeys::EdgeType>`; the trigger's padding band, left edge only today.
- `maxColumns`, `minColumnWidth`, `maxColumnWidth` — the opened list's grid and width bounds.
- `listBackgroundKey`, `listOutlineKey` — the opened list panel's own colour keys.
- `fixedWidth`, `fixedHeight` — the shared per-axis fixed-size fields (resizes plan §4.2).

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/MenuDropdownConfig.h`](src/Graphics/Configs/Components/MenuDropdownConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.cpp`](src/Graphics/Components/Interactive/MenuDropdownComponent.cpp)
- [`src/Graphics/Configs/Components/MenuItemConfig.h`](src/Graphics/Configs/Components/MenuItemConfig.h)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)

## Opening upward (2026-10-03)

`opensUpward` makes the list open above its trigger, so a trigger near the window's bottom edge, like the keyboard strip's, keeps its list on screen.
