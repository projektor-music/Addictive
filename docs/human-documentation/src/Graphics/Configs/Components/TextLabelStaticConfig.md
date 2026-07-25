# TextLabelStaticConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md) — the component this styles.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](docs/conventions.md) → "Standardized behavioral config fields" — this config is one of the two existing correct examples (`MenuItemConfig` is the other) the standardization effort should bring every other text-rendering config in line with.

## Role
Visual style data for [`TextLabelStaticComponent`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md): text colour, font, size, italics, and justification. The displayed string stays a per-instance constructor argument.

## Design reasoning

**This config's `textHeight` field is a correct reference example, not a gap.** `TextLabelStaticComponent::paint()` reads `config.getTextHeight()` directly to size its font — unlike [`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md) (has the field, doesn't use it for font size), [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)/[`ButtonIconConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md) (no field at all), and [`TextLabelDraggableConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) (no field at all). This file, along with [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md), is what the future standardization pass should generalize outward to the other text-rendering configs, not something that itself needs fixing.

## History & evolution

**Created as a new widget during the [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) redesign (`a7d2200`, 2026-07-01).** `TextLabelStaticConfig`/`TextLabelStaticComponent` did not exist first — they were split *out* of the draggable text label when `TuningComponent` needed field *descriptors* (labels that are only labels, never draggable). This is the "label" half of a `TextLabel` → `TextLabelStatic` / `TextLabelDraggable` split, the same single-functionality granularity principle behind `Button` → `ButtonText`/`ButtonIcon` (see [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)'s History). `TuningComponent` was the first consumer to force "a label that is only a label" into existence.

**`textHeight` here has always correctly driven font size** — this config (with `MenuItemConfig`) is one of the two *reference examples* the later font-size standardization pass should generalize to the button/dropdown/draggable configs that hardcode or misuse font size, not something needing repair itself.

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

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/TextLabelStaticConfig.h`](src/Graphics/Configs/Components/TextLabelStaticConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Components/ButtonIconConfig.h`](src/Graphics/Configs/Components/ButtonIconConfig.h)
- [`src/Graphics/Configs/Components/ButtonTextConfig.h`](src/Graphics/Configs/Components/ButtonTextConfig.h)
- [`src/Graphics/Configs/Components/HeaderConfig.h`](src/Graphics/Configs/Components/HeaderConfig.h)
- [`src/Graphics/Configs/Components/MenuItemConfig.h`](src/Graphics/Configs/Components/MenuItemConfig.h)
- [`src/Graphics/Configs/Components/TextLabelDraggableConfig.h`](src/Graphics/Configs/Components/TextLabelDraggableConfig.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)
