# MenuItemConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Components/MenuItemConfig.h`](../../../../../../src/Graphics/Configs/Components/MenuItemConfig.h).
- [`../../Components/Interactive/MenuItemComponent.md`](../../Components/Interactive/MenuItemComponent.md) — the component this styles, including why `getIndex()` is unused groundwork.
- [`MenuDropdownConfig.md`](MenuDropdownConfig.md) — shares `StateColorType` keys with this config via `PresetBrowserMenu_*`; that file's trigger has the font-size gap this one doesn't.
- [`../_module.md`](../_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](../../../../../conventions.md) → "Standardized behavioral config fields" — this config is one of the two existing correct examples (`TextLabelStaticConfig` is the other).

## Role
Visual style data for `MenuItemComponent` rows: colours (shared with `MenuDropdownConfig`'s trigger where co-located), font, row height, and a bottom-divider line in place of the rounded-rect border its colour-role shape otherwise mirrors from `ButtonTextConfig`.

## Design reasoning

**`textHeight` correctly drives font size here — a reference example, not a gap.** `MenuItemComponent::paint()` reads `config.getTextHeight()` directly, unlike its sibling `MenuDropdownConfig` (no such field) built in the same commit. Along with `TextLabelStaticConfig`, this is one of the two configs the future font-size standardization pass should generalize outward from.

**`rowHeight` is a layout value stored on the config, not a purely visual one** — it drives `ListHolder::getPreferredHeight()`'s total list height, making row sizing itself part of the shared style rather than something `MenuDropdownComponent` computes independently.

## Reference

Every member of `MenuItemConfig`, one line each:

- `MenuItemConfig(backgroundKey, outlineKey, textKey, font, textHeight, textOffset, outlineWidth, rowHeight, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object.
- `getBackgroundKey() const` — returns `backgroundKey`; `StateColorType` role, shared with `MenuDropdownConfig`'s trigger.
- `getOutlineKey() const` — returns `outlineKey`; `StateColorType` role, shared with `MenuDropdownConfig`'s trigger.
- `getTextKey() const` — returns `textKey`; `StateColorType` role, shared with `MenuDropdownConfig`'s trigger.
- `getFont() const` — returns `font`, the row-label typeface.
- `getTextHeight() const` — returns `textHeight`; correctly consumed; see Design reasoning.
- `getTextOffset() const` — returns `textOffset`, the label's left x-offset.
- `getOutlineWidth() const` — returns `outlineWidth`; reused as bottom-divider thickness, not a rounded-rect stroke (rows tile edge-to-edge).
- `getRowHeight() const` — returns `rowHeight`; drives the owning `ListHolder`'s total height.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site, independent of `rowHeight` above).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `backgroundKey`, `outlineKey`, `textKey` *(private)* — `StateColorType` roles.
- `font` *(private)* — the row-label typeface.
- `textHeight` *(private)* — row-label font height.
- `textOffset` *(private)* — row-label's left x-offset.
- `outlineWidth` *(private)* — bottom-divider thickness.
- `rowHeight` *(private)* — fixed pixel height of one row.
- `fixedWidth`, `fixedHeight` *(private)* — the shared per-axis fixed-size fields (resizes plan §4.2).
