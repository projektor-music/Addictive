# MenuItemConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md) — the component this styles, including why `getIndex()` is unused groundwork.
- [`docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md) — shares `StateColorType` keys with this config via `PresetBrowserMenu_*`; that file's trigger has the font-size gap this one doesn't.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](docs/conventions.md) → "Standardized behavioral config fields" — this config is one of the two existing correct examples (`TextLabelStaticConfig` is the other).

## Role
Visual style data for [`MenuItemComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md) rows: colours (shared with [`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md)'s trigger where co-located), font, row height, and a bottom-divider line in place of the rounded-rect border its colour-role shape otherwise mirrors from [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md).

## Design reasoning

**`textHeight` correctly drives font size here — a reference example, not a gap.** `MenuItemComponent::paint()` reads `config.getTextHeight()` directly, unlike its sibling `MenuDropdownConfig` (no such field) built in the same commit. Along with [`TextLabelStaticConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelStaticConfig.md), this was one of the two configs the 2026-07-26 font-size standardization pass generalized outward from — including this config's field *ordering* (`textHeight` directly after `font`), which the four fixed configs adopted verbatim.

**`rowHeight` is a layout value stored on the config, not a purely visual one** — it drives `ListHolder::getPreferredHeight()`'s total list height, making row sizing itself part of the shared style rather than something [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md) computes independently.

## History & evolution

**`textOffset` became `MenuItem_Padding` on 2026-08-07.** It was a plain `int` of 6, applied as `getLocalBounds().withTrimmedLeft(textOffset)` before drawing the label — a left padding by any reading, and the purest one in the codebase. `paint()` now draws into `getContentBounds()` and the arithmetic is gone.

**It converted alongside [`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md)'s identical field, and that pairing is the point.** `textOffset` existed on *three* configs; the rollout's scoping had listed only this one. Converting it alone would have left a shared field name meaning "a padding key" here and "a plain int" on the other two — exactly the divergence that had already bitten `textHeight` three days earlier, and which `conventions.md`'s standardized-field rule exists to prevent. Both menu configs changed in one pass.

**[`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md) kept its `textOffset`, deliberately.** There the number is *both* a rectangle's X position *and* a term in a width sum (`textWidth + getTextOffset()`), so it is not the same concept wearing the same name. That is the case worth remembering: the standardized-field rule is about concepts, and identical names do not always share one — the test is what the number is *used for*.

**One of the four `StateColorConfig`-motivating configs, and half of a permanently co-located sharing pair.** `MenuItemConfig` carried the same 9-field colour duplication as the button configs (see [`docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md)'s History). It also shares its `StateColorType` colour keys with `MenuDropdownConfig`'s trigger via the `PresetBrowserMenu_*` co-location rule — the dropdown owns and builds its rows, so the two are co-located by design (see [`docs/human-documentation/src/Graphics/Configs/ConfigKeys.md`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md)'s History for how that sharing rule was settled).

**`textHeight` was built to drive font size correctly from the start** — unlike its sibling `MenuDropdownConfig`, built in the same commit, which has no such field and hardcodes `.withHeight(14.0f)`. Along with `TextLabelStaticConfig`, this config was a *reference example* the 2026-07-26 font-size standardization pass (`conventions.md`'s "Standardized behavioral config fields") generalized outward from, not a config that needed fixing. Its `outlineWidth` was repurposed as a bottom-divider thickness (rows tile edge-to-edge) rather than a rounded-rect stroke, and `rowHeight` was deliberately stored here as shared style data rather than computed by `MenuDropdownComponent`.

## Reference

Every member of `MenuItemConfig`, one line each, grouped by role.

**Constructor**
- `MenuItemConfig(backgroundKey, outlineKey, textKey, font, textHeight, outlineWidth, rowHeight, fixedWidth = std::nullopt, fixedHeight = std::nullopt, paddingKey = std::nullopt)` — constructs the value object.

**Getters**
- `getBackgroundKey() const` — returns `backgroundKey`; `StateColorType` role, shared with `MenuDropdownConfig`'s trigger.
- `getOutlineKey() const` — returns `outlineKey`; `StateColorType` role, shared with `MenuDropdownConfig`'s trigger.
- `getTextKey() const` — returns `textKey`; `StateColorType` role, shared with `MenuDropdownConfig`'s trigger.
- `getFont() const` — returns `font`, the row-label typeface.
- `getTextHeight() const` — returns `textHeight`; correctly consumed; see Design reasoning.
- `getPaddingKey() const` — returns `paddingKey` (`std::optional<ConfigKeys::EdgeType>`); `MenuItem_Padding`, whose left edge insets the label. Replaced a `textOffset` int on 2026-08-07 — see History.
- `getOutlineWidth() const` — returns `outlineWidth`; reused as bottom-divider thickness, not a rounded-rect stroke (rows tile edge-to-edge).
- `getRowHeight() const` — returns `rowHeight`; drives the owning `ListHolder`'s total height.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site, independent of `rowHeight` above).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.

**Private members**
- `backgroundKey`, `outlineKey`, `textKey` — `StateColorType` roles.
- `font` — the row-label typeface.
- `textHeight` — row-label font height.
- `paddingKey` — `std::optional<ConfigKeys::EdgeType>`; the row's padding band, left edge only today.
- `outlineWidth` — bottom-divider thickness.
- `rowHeight` — fixed pixel height of one row.
- `fixedWidth`, `fixedHeight` — the shared per-axis fixed-size fields (resizes plan §4.2).

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/MenuItemConfig.h`](src/Graphics/Configs/Components/MenuItemConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Components/ButtonTextConfig.h`](src/Graphics/Configs/Components/ButtonTextConfig.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.cpp`](src/Graphics/Components/Interactive/MenuDropdownComponent.cpp)
- [`src/Graphics/Configs/Components/MenuDropdownConfig.h`](src/Graphics/Configs/Components/MenuDropdownConfig.h)
- [`src/Graphics/Components/Interactive/MenuItemComponent.h`](src/Graphics/Components/Interactive/MenuItemComponent.h)
- [`src/Graphics/Components/Interactive/MenuItemComponent.cpp`](src/Graphics/Components/Interactive/MenuItemComponent.cpp)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
- [`src/Graphics/Configs/Components/TextLabelStaticConfig.h`](src/Graphics/Configs/Components/TextLabelStaticConfig.h)
