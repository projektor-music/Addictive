# ButtonTextConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Components/ButtonTextConfig.h`](../../../../../../src/Graphics/Configs/Components/ButtonTextConfig.h).
- [`../../Components/ButtonTextComponent.md`](../../Components/ButtonTextComponent.md) — the component this styles; the hover-state/live-repaint gap and hardcoded-font-height gap are covered there and in `_module.md`, not repeated here.
- [`ButtonIconConfig.md`](ButtonIconConfig.md) — the sibling this mirrors field-for-field.
- [`../_module.md`](../_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](../../../../../conventions.md) → "Standardized behavioral config fields" — the convention this config's missing font-size field is now tracked under.

## Role
Visual style data for `ButtonTextComponent`: background/outline/text colour roles, font typeface, and outline geometry. The button's label stays a per-instance constructor argument.

## Design reasoning

**No `textHeight`-equivalent field exists at all — the font size has nowhere to live even if `paint()` were fixed.** Unlike `HeaderConfig` (which has `textHeight` but doesn't use it for font size, see `HeaderConfig.md`) or `TextLabelStaticConfig`/`MenuItemConfig` (which have it and use it correctly), `ButtonTextConfig` has no equivalent field whatsoever — `ButtonTextComponent::paint()`'s hardcoded `.withHeight(14.0f)` has nothing to read from even in principle. This is the same gap tracked in `_module.md` and `conventions.md`'s "Standardized behavioral config fields," not a separate issue.

**`outlineWidth`/`outlineRounding` show the gap is specifically about font size, not general under-configuration.** These two are correctly externalized per-config floats, not hardcoded constants — the button's border geometry was done the "right" way from the start, which reinforces that the missing font-size field is a specific, isolated gap rather than evidence this config type was built carelessly.

## Reference

Every member of `ButtonTextConfig`, one line each:

- `ButtonTextConfig(backgroundKey, outlineKey, textKey, font, outlineWidth, outlineRounding, resizes)` — constructs the value object.
- `getBackgroundKey() const` — returns `backgroundKey`, a 3-state (`base`/`hover`/`select`) `StateColorType` role.
- `getOutlineKey() const` — returns `outlineKey`, a 3-state `StateColorType` role.
- `getTextKey() const` — returns `textKey`, a 3-state `StateColorType` role.
- `getFont() const` — returns `font`; typeface only, no field for rendered size (see Design reasoning).
- `getOutlineWidth() const` — returns `outlineWidth`; correctly config-driven border geometry.
- `getOutlineRounding() const` — returns `outlineRounding`; correctly config-driven border geometry.
- `isResizable() const` — returns `resizable`.
- `backgroundKey`, `outlineKey`, `textKey` *(private)* — 3-state `StateColorType` roles.
- `font` *(private)* — the label typeface.
- `outlineWidth`, `outlineRounding` *(private)* — border geometry floats.
- `resizable` *(private)* — the shared `resizes` flag.
