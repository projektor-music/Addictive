# ButtonIconConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md) — the sibling this mirrors field-for-field (per its own doc comment); read that file first, this doc only covers what differs.
- [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md) — the component this styles, including the `IconManager` proposal for the glyph itself.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Visual style data for [`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md) — background/outline/icon colour roles, icon font, and outline geometry. Mirrors [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md) with icon colour states in place of text colour states.

## Design reasoning

Same reasoning as `ButtonTextConfig`: no font-size field exists (see that file and `_module.md`'s hardcoded-font-height entry), and `outlineWidth`/`outlineRounding` are correctly externalized, isolating the gap to font size specifically.

**The icon glyph itself lives outside this config entirely.** Unlike the colour/font/outline style, the actual glyph (`juce::String`, a Phosphor private-use-area codepoint) is a per-instance constructor argument on `ButtonIconComponent`, not a `ButtonIconConfig` field — consistent with the project's content-vs-style split (`conventions.md`). The proposed future `IconManager` (see `ButtonIconComponent.md`) would change *how* that glyph is looked up at each call site, not move it into this config.

## History & evolution

Same arc as [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)'s History — read that first. `ButtonIconConfig` is the icon half of the `Button` → `ButtonText`/`ButtonIcon` single-functionality split; it is one of the four configs whose 9-field colour duplication motivated [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md); and the bare-`Component`-vs-`juce::Button` choice is the same AI-delegated, reversible decision. Nothing about the icon config's own history diverges from the text config's — the only structural difference is that the glyph itself stays a per-instance constructor argument on the component, never a config field (the content-vs-style split), which the future `IconManager` would change the *lookup* of, not the ownership.

## Reference

Every member of `ButtonIconConfig`, one line each:

- `ButtonIconConfig(backgroundKey, outlineKey, iconKey, font, outlineWidth, outlineRounding, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object.
- `getBackgroundKey() const` — returns `backgroundKey`, a `StateColorType` role.
- `getOutlineKey() const` — returns `outlineKey`, a `StateColorType` role.
- `getIconKey() const` — returns `iconKey`, a `StateColorType` role.
- `getFont() const` — returns `font`, the icon typeface (`FontManager::Icon`); no rendered-size field, same gap as `ButtonTextConfig`.
- `getOutlineWidth() const` — returns `outlineWidth`; correctly config-driven border geometry.
- `getOutlineRounding() const` — returns `outlineRounding`; correctly config-driven border geometry.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `backgroundKey`, `outlineKey`, `iconKey` *(private)* — `StateColorType` roles.
- `font` *(private)* — the icon typeface.
- `outlineWidth`, `outlineRounding` *(private)* — border geometry floats.
- `fixedWidth`, `fixedHeight` *(private)* — the shared per-axis fixed-size fields (resizes plan §4.2).

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/ButtonIconConfig.h`](src/Graphics/Configs/Components/ButtonIconConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Graphics/Configs/Components/ButtonTextConfig.h`](src/Graphics/Configs/Components/ButtonTextConfig.h)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
