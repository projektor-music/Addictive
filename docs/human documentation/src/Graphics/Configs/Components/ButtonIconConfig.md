# ButtonIconConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Components/ButtonIconConfig.h`](../../../../../../src/Graphics/Configs/Components/ButtonIconConfig.h).
- [`ButtonTextConfig.md`](ButtonTextConfig.md) — the sibling this mirrors field-for-field (per its own doc comment); read that file first, this doc only covers what differs.
- [`../../Components/ButtonIconComponent.md`](../../Components/ButtonIconComponent.md) — the component this styles, including the `IconManager` proposal for the glyph itself.
- [`../_module.md`](../_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Visual style data for `ButtonIconComponent` — background/outline/icon colour roles, icon font, and outline geometry. Mirrors `ButtonTextConfig` with icon colour states in place of text colour states.

## Design reasoning

Same reasoning as `ButtonTextConfig`: no font-size field exists (see that file and `_module.md`'s hardcoded-font-height entry), and `outlineWidth`/`outlineRounding` are correctly externalized, isolating the gap to font size specifically.

**The icon glyph itself lives outside this config entirely.** Unlike the colour/font/outline style, the actual glyph (`juce::String`, a Phosphor private-use-area codepoint) is a per-instance constructor argument on `ButtonIconComponent`, not a `ButtonIconConfig` field — consistent with the project's content-vs-style split (`conventions.md`). The proposed future `IconManager` (see `ButtonIconComponent.md`) would change *how* that glyph is looked up at each call site, not move it into this config.

## Reference

Every member of `ButtonIconConfig`, one line each:

- `ButtonIconConfig(backgroundKey, outlineKey, iconKey, font, outlineWidth, outlineRounding, resizes)` — constructs the value object.
- `getBackgroundKey() const` — returns `backgroundKey`, a 3-state `StateColorType` role.
- `getOutlineKey() const` — returns `outlineKey`, a 3-state `StateColorType` role.
- `getIconKey() const` — returns `iconKey`, a 3-state `StateColorType` role.
- `getFont() const` — returns `font`, the icon typeface (`FontManager::Icon`); no rendered-size field, same gap as `ButtonTextConfig`.
- `getOutlineWidth() const` — returns `outlineWidth`; correctly config-driven border geometry.
- `getOutlineRounding() const` — returns `outlineRounding`; correctly config-driven border geometry.
- `isResizable() const` — returns `resizable`.
- `backgroundKey`, `outlineKey`, `iconKey` *(private)* — 3-state `StateColorType` roles.
- `font` *(private)* — the icon typeface.
- `outlineWidth`, `outlineRounding` *(private)* — border geometry floats.
- `resizable` *(private)* — the shared `resizes` flag.
