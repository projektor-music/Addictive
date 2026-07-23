# TextLabelStaticConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Components/TextLabelStaticConfig.h`](../../../../../../src/Graphics/Configs/Components/TextLabelStaticConfig.h).
- [`../../Components/General/TextLabelStaticComponent.md`](../../Components/General/TextLabelStaticComponent.md) — the component this styles.
- [`../_module.md`](../_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](../../../../../conventions.md) → "Standardized behavioral config fields" — this config is one of the two existing correct examples (`MenuItemConfig` is the other) the standardization effort should bring every other text-rendering config in line with.

## Role
Visual style data for `TextLabelStaticComponent`: text colour, font, size, italics, and justification. The displayed string stays a per-instance constructor argument.

## Design reasoning

**This config's `textHeight` field is a correct reference example, not a gap.** `TextLabelStaticComponent::paint()` reads `config.getTextHeight()` directly to size its font — unlike `HeaderConfig` (has the field, doesn't use it for font size), `ButtonTextConfig`/`ButtonIconConfig` (no field at all), and `TextLabelDraggableConfig` (no field at all). This file, along with `MenuItemConfig`, is what the future standardization pass should generalize outward to the other text-rendering configs, not something that itself needs fixing.

## Reference

Every member of `TextLabelStaticConfig`, one line each:

- `TextLabelStaticConfig(textKey, font, textHeight, isItalic, justification, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object.
- `getTextKey() const` — returns `textKey`, a single-state `StateColorType` role (no hover/select, non-interactive widget).
- `getFont() const` — returns `font`; correctly consumed by `TextLabelStaticComponent::paint()`.
- `getTextHeight() const` — returns `textHeight`; correctly consumed by `paint()` — the reference example for the font-size standardization effort.
- `isItalic() const` — returns `italic`; correctly consumed.
- `getJustification() const` — returns `justification`; correctly consumed.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `textKey` *(private)* — single-state `StateColorType` role.
- `font` *(private)* — the label typeface.
- `textHeight` *(private)* — font height in pixels.
- `italic` *(private)* — whether the font renders italicised.
- `justification` *(private)* — text alignment within the component's bounds.
- `fixedWidth`, `fixedHeight` *(private)* — the shared per-axis fixed-size fields (resizes plan §4.2).
