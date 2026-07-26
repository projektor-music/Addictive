# ButtonTextConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md) — the component this styles; the hover-state/live-repaint gap and hardcoded-font-height gap are covered there and in `_module.md`, not repeated here.
- [`docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md) — the sibling this mirrors field-for-field.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](docs/conventions.md) → "Standardized behavioral config fields" — the convention this config's missing font-size field is now tracked under.

## Role
Visual style data for [`ButtonTextComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md): background/outline/text colour roles, font typeface, and outline geometry. The button's label stays a per-instance constructor argument.

## Design reasoning

**Gained `textHeight` on 2026-07-26, closing the gap this section used to describe.** Unlike [`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md) (which has `textHeight` but doesn't use it for font size, see `HeaderConfig.md`) or [`TextLabelStaticConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelStaticConfig.md)/[`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md) (which have it and use it correctly), `ButtonTextConfig` previously had no equivalent field whatsoever, so `ButtonTextComponent::paint()`'s hardcoded `.withHeight(14.0f)` had nothing to read from even in principle. The field now sits directly after `font`, matching `MenuItemConfig`'s ordering, and `paint()` reads it. **It was fixed as part of one pass across all four affected configs rather than on its own** — that is what `conventions.md`'s "Standardized behavioral config fields" asks for, and fixing this file alone would have been the very thing that convention exists to prevent. The authored value is `14`, the literal that was there before, so nothing rendered changed.

**`outlineWidth`/`outlineRounding` show the gap is specifically about font size, not general under-configuration.** These two are correctly externalized per-config floats, not hardcoded constants — the button's border geometry was done the "right" way from the start, which reinforces that the missing font-size field is a specific, isolated gap rather than evidence this config type was built carelessly.

## History & evolution

**`ButtonTextConfig` is one half of a `Button` → `ButtonText` / `ButtonIcon` split — the single-functionality granularity principle.** The project deliberately prefers many small single-main-function components over few configurable multi-purpose ones ("guard having too many complex components that do many many things"), and a functional axis — here text-label vs. icon — counts as a reason to split. The same principle produced `TextLabel` → `TextLabelStatic`/`TextLabelDraggable`, `BoxSlider` → `BoxSliderHorizontal`/`BoxSliderVertical`, and `Viewport` → `ViewportHorizontal`; these are one decision, not four independent naming calls (now the deeper rationale behind `conventions.md`'s primary-function-first naming rule). The paired [`ButtonIconConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md) mirrors this one field-for-field with icon colour states in place of text.

**One of the four configs whose real duplication motivated `StateColorConfig`.** `ButtonTextConfig`, `ButtonIconConfig`, `MenuItemConfig`, and [`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md) are the only configs that actually carried the 9-field background/outline/text × base/hover/clicked duplication a shared colour-role type removes — see [`docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md)'s History.

**Historical note, not a rule:** a 2026-07-04 visual regression rendered all text buttons/labels in one font. It was **not** caused by any refactor under way — `TabButton` (a `ButtonTextType`), `PresetBrowserMenuItem` and `PresetBrowserMenuDropdown` had carried `FontManager::Small` instead of `FontManager::Main` as pre-existing bad data in [`ConfigFactory.cpp`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md), confirmed via `git log -p` (`638fec2`).

**Whether buttons should wrap `juce::Button` at all is an open, reversible decision.** Building `ButtonTextComponent` from a bare `Component` rather than `juce::Button` was an AI-suggested choice the developer accepted on trust (he hadn't read those JUCE classes), *not* an independently reasoned rejection — "if the need arises to later have them inherit from their actual component we can do that later still." Contrast the slider wrap, which was a deliberate developer decision to reuse JUCE's slider boilerplate. Recorded honestly as delegated-and-reversible, not dressed in an invented rationale.

## Reference

Every member of `ButtonTextConfig`, one line each:

- `ButtonTextConfig(backgroundKey, outlineKey, textKey, font, textHeight, outlineWidth, outlineRounding, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object.
- `getBackgroundKey() const` — returns `backgroundKey`, a `StateColorType` role (base + `Hover`/`Select` today).
- `getOutlineKey() const` — returns `outlineKey`, a `StateColorType` role.
- `getTextKey() const` — returns `textKey`, a `StateColorType` role.
- `getFont() const` — returns `font`, the label typeface.
- `getTextHeight() const` — returns `textHeight`, the label's rendered pixel height; `14`.
- `getOutlineWidth() const` — returns `outlineWidth`; correctly config-driven border geometry.
- `getOutlineRounding() const` — returns `outlineRounding`; correctly config-driven border geometry.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `backgroundKey`, `outlineKey`, `textKey` *(private)* — `StateColorType` roles.
- `font` *(private)* — the label typeface.
- `textHeight` *(private)* — the label's rendered pixel height.
- `outlineWidth`, `outlineRounding` *(private)* — border geometry floats.
- `fixedWidth`, `fixedHeight` *(private)* — the shared per-axis fixed-size fields (resizes plan §4.2).

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/ButtonTextConfig.h`](src/Graphics/Configs/Components/ButtonTextConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Components/ButtonIconConfig.h`](src/Graphics/Configs/Components/ButtonIconConfig.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/Components/HeaderConfig.h`](src/Graphics/Configs/Components/HeaderConfig.h)
- [`src/Graphics/Configs/Components/MenuDropdownConfig.h`](src/Graphics/Configs/Components/MenuDropdownConfig.h)
- [`src/Graphics/Configs/Components/MenuItemConfig.h`](src/Graphics/Configs/Components/MenuItemConfig.h)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
- [`src/Graphics/Configs/Components/TextLabelStaticConfig.h`](src/Graphics/Configs/Components/TextLabelStaticConfig.h)
