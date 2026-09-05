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

**It gained a `marginKey` on 2026-09-05, and the interesting part is how long the gap survived.** Every other widget config in the library already carried one — `TextLabelStaticConfig`, `TextLabelDraggableConfig`, `MenuDropdownConfig`, `KnobConfig`, both box sliders, `ButtonIconConfig` — and this one simply did not. Nothing failed as a result, because a config that cannot carry a value is indistinguishable from one whose value happens to be zero.

**The gap had already produced a dead key.** `ConfigKeys::OutputToggleButton_Margin` was registered at `EdgeConfig(3)` and read by nobody from the day it was written, because the config had nowhere to carry it — the mirror image of the 2026-09-04 finding where `OutputSectionConfig`'s `paddingKey` reached its config and was consumed by nobody. Both are the same defect seen from opposite ends: a chain of config → getter → stored → consumed that compiles perfectly with one hop missing.

**Nothing existing moved when it was added.** The parameter defaults to `std::nullopt` and only the scale unit's toggle authors one, so the three other button configs render exactly as before — confirmed by the screenshot suite, where the `CloseButton`, `MinimizeButton`, `TabButton` and output-module baselines all stayed at 0.00% differing while the four scale baselines moved.


**`ButtonTextConfig` is one half of a `Button` → `ButtonText` / `ButtonIcon` split — the single-functionality granularity principle.** The project deliberately prefers many small single-main-function components over few configurable multi-purpose ones ("guard having too many complex components that do many many things"), and a functional axis — here text-label vs. icon — counts as a reason to split. The same principle produced `TextLabel` → `TextLabelStatic`/`TextLabelDraggable`, `BoxSlider` → `BoxSliderHorizontal`/`BoxSliderVertical`, and `Viewport` → `ViewportHorizontal`; these are one decision, not four independent naming calls (now the deeper rationale behind `conventions.md`'s primary-function-first naming rule). The paired [`ButtonIconConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md) mirrors this one field-for-field with icon colour states in place of text.

**One of the four configs whose real duplication motivated `StateColorConfig`.** `ButtonTextConfig`, `ButtonIconConfig`, `MenuItemConfig`, and [`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md) are the only configs that actually carried the 9-field background/outline/text × base/hover/clicked duplication a shared colour-role type removes — see [`docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md)'s History.

**Historical note, not a rule:** a 2026-07-04 visual regression rendered all text buttons/labels in one font. It was **not** caused by any refactor under way — `TabButton` (a `ButtonTextType`), `PresetBrowserMenuItem` and `PresetBrowserMenuDropdown` had carried `FontManager::Small` instead of `FontManager::Main` as pre-existing bad data in [`ConfigFactory.cpp`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md), confirmed via `git log -p` (`638fec2`).

**Whether buttons should wrap `juce::Button` at all is an open, reversible decision.** Building `ButtonTextComponent` from a bare `Component` rather than `juce::Button` was an AI-suggested choice the developer accepted on trust (he hadn't read those JUCE classes), *not* an independently reasoned rejection — "if the need arises to later have them inherit from their actual component we can do that later still." Contrast the slider wrap, which was a deliberate developer decision to reuse JUCE's slider boilerplate. Recorded honestly as delegated-and-reversible, not dressed in an invented rationale.

## Reference

Every member of `ButtonTextConfig`, one line each:

- `ButtonTextConfig(backgroundKey, outlineKey, textKey, font, textHeight, outlineWidth, outlineRounding, latching = false, fixedWidth = std::nullopt, fixedHeight = std::nullopt, marginKey = std::nullopt)` — constructs the value object.
- `getBackgroundKey() const` — returns `backgroundKey`, a `StateColorType` role (base + `Hover`/`Select` today).
- `getOutlineKey() const` — returns `outlineKey`, a `StateColorType` role.
- `getTextKey() const` — returns `textKey`, a `StateColorType` role.
- `getFont() const` — returns `font`, the label typeface.
- `getTextHeight() const` — returns `textHeight`, the label's rendered pixel height; `14`.
- `getOutlineWidth() const` — returns `outlineWidth`; correctly config-driven border geometry.
- `getOutlineRounding() const` — returns `outlineRounding`; correctly config-driven border geometry.
- `isLatching() const` — returns `latching`: whether a **click** flips the button's latched state. Added 2026-09-05 to fix a live bug, not as a refinement — latching had applied to every click of every button, which silently turned the four navigation tabs and the header's close/minimize buttons into toggles. Defaults to `false` so a button cannot acquire the behaviour by omission; only `OutputToggleButton` and `MusicalScaleToggleButton` pass `true`.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `getMarginKey() const` — returns `marginKey`, the band outside the button's border it is given but does not draw in. Added 2026-09-05; `std::nullopt` on every button but the scale unit's toggle, so no existing button moved.
- `backgroundKey`, `outlineKey`, `textKey` *(private)* — `StateColorType` roles.
- `font` *(private)* — the label typeface.
- `textHeight` *(private)* — the label's rendered pixel height.
- `outlineWidth`, `outlineRounding` *(private)* — border geometry floats.
- `fixedWidth`, `fixedHeight` *(private)* — the shared per-axis fixed-size fields (resizes plan §4.2).
- `marginKey` *(private)* — the shared box-model margin field every other widget config already carried.
- `latching` *(private)* — behaviour rather than style, and here anyway: it is a property of the button **kind**, not of an instance, and the config is what already distinguishes kinds. A per-instance setter would have let two buttons of one kind disagree for no reason.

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
