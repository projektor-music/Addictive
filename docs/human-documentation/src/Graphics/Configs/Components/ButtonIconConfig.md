# ButtonIconConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md) — the sibling this mirrors field-for-field (per its own doc comment); read that file first, this doc only covers what differs.
- [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md) — the component this styles, including the `IconManager` proposal for the glyph itself.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Visual style data for [`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md) — background/outline/icon colour roles, icon font, and outline geometry. Mirrors [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md) with icon colour states in place of text colour states.

## Design reasoning

Same reasoning as `ButtonTextConfig`, including its font-size field: `textHeight` was added here on 2026-07-26 in the same pass, authored at `14` — the literal `ButtonIconComponent::paint()` previously hardcoded — so the glyph renders unchanged. `outlineWidth`/`outlineRounding` were already correctly externalized.

**The icon glyph itself lives outside this config entirely.** Unlike the colour/font/outline style, the actual glyph (`juce::String`, a Phosphor private-use-area codepoint) is a per-instance constructor argument on `ButtonIconComponent`, not a `ButtonIconConfig` field — consistent with the project's content-vs-style split (`conventions.md`). The proposed future `IconManager` (see `ButtonIconComponent.md`) would change *how* that glyph is looked up at each call site, not move it into this config.

## History & evolution

Same arc as [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)'s History — read that first. `ButtonIconConfig` is the icon half of the `Button` → `ButtonText`/`ButtonIcon` single-functionality split; it is one of the four configs whose 9-field colour duplication motivated [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md); and the bare-`Component`-vs-`juce::Button` choice is the same AI-delegated, reversible decision. Nothing about the icon config's own history diverges from the text config's — the only structural difference is that the glyph itself stays a per-instance constructor argument on the component, never a config field (the content-vs-style split), which the future `IconManager` would change the *lookup* of, not the ownership.

## Reference

Every member of `ButtonIconConfig`, one line each:

- `ButtonIconConfig(backgroundKey, outlineKey, iconKey, font, textHeight, outlineWidth, outlineRounding, fixedWidth = std::nullopt, fixedHeight = std::nullopt, marginKey = std::nullopt)` — constructs the value object.
- `getTextHeight() const` — returns `textHeight`, the glyph's rendered pixel height; `14`.
- `getBackgroundKey() const` — returns `backgroundKey`, a `StateColorType` role.
- `getOutlineKey() const` — returns `outlineKey`, a `StateColorType` role.
- `getIconKey() const` — returns `iconKey`, a `StateColorType` role.
- `getFont() const` — returns `font`, the icon typeface (`FontManager::Icon`).
- `getOutlineWidth() const` — returns `outlineWidth`; correctly config-driven border geometry.
- `getOutlineRounding() const` — returns `outlineRounding`; correctly config-driven border geometry.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `getMarginKey() const` — returns `marginKey`, the [`EdgeConfig`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) key for the band outside this element's border, or `std::nullopt`. Added 2026-07-30 with the preset browser's box-model conversion; the component forwards it via `BaseComponent::getMarginKey()` and paints inside `getBorderBounds()`. There is deliberately no `paddingKey` — nothing reads one here yet, and a field with no reader is what the box-model design set out to avoid.
- `backgroundKey`, `outlineKey`, `iconKey` *(private)* — `StateColorType` roles.
- `font` *(private)* — the icon typeface.
- `textHeight` *(private)* — the glyph's rendered pixel height.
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

## Latching (2026-10-03)

`latching` mirrors `ButtonTextConfig`'s, added for the voice section's computer-keyboard toggle.
