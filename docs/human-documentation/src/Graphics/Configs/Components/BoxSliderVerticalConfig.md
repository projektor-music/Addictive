# BoxSliderVerticalConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/Components/BoxSliderHorizontalConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderHorizontalConfig.md) — identical field shape and reasoning; read that file first.
- [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md) — the component this styles, including the hardcoded 0..1 range (a component-level decision, not reflected in this config).
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Visual style data plus drag behaviour for [`BoxSliderVerticalComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md) — field-for-field identical in shape to [`BoxSliderHorizontalConfig`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderHorizontalConfig.md).

## Design reasoning

**`outlineWidth` is read twice per `paint()`, and that is the point of it being one field.** The box's stroke is drawn at this width and the value fill is then inset by the same amount, so the fill sits inside the outline rather than under it. Before 2026-07-26 both were the bare literal `1` in the component, which meant two independent numbers that merely happened to agree; the component now reads the field once into a local and uses it for both. Added in the four-config `outlineWidth` standardization pass (`docs/conventions.md` → "Standardized behavioral config fields"), authored at `1.0f` so nothing rendered changed.

No differences from `BoxSliderHorizontalConfig` at the config level — see that file. The one real divergence between the horizontal/vertical pair (the vertical component's hardcoded `setRange(0.0, 1.0, ...)`) lives in `BoxSliderVerticalComponent`'s constructor, not in this config, since neither `BoxSliderHorizontalConfig` nor this file stores a value range at all.

**Gained `marginKey` and `paddingKey` (2026-08-20)**, matching the shape the five `BaseComponent`-family configs already used. Both are `std::nullopt` for now — the fields exist because [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) made the whole family capable of carrying them, and only the horizontal slider authored one, so a single screenshot diff would have a single cause. **Note the gap this leaves:** `BoxSliderVerticalComponent::paint()` still uses `fillAll()`/`getLocalBounds()`, so authoring a margin here would have no visible effect until that paint is moved to `getBorderBounds()` the way the horizontal slider's was.

## History & evolution

The vertical half of the `BoxSlider` → `BoxSliderHorizontal`/`BoxSliderVertical` directional split — see [`docs/human-documentation/src/Graphics/Configs/Components/BoxSliderHorizontalConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderHorizontalConfig.md)'s History for the shared arc (the single-functionality granularity principle, the deliberate `juce::Slider` wrap, and `modulatable`/`reverseValue` as groundwork). Nothing about the vertical config's history diverges; the only real horizontal/vertical difference (the vertical component's hardcoded `setRange(0.0, 1.0, …)`) lives on the component, not either config.

## Reference

Every member of `BoxSliderVerticalConfig`, one line each — identical shape to `BoxSliderHorizontalConfig`:

- `BoxSliderVerticalConfig(backgroundKey, outlineKey, valueDisplayKey, outlineWidth, modulatable, reverseValue, dragSensitivity, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object.
- `getBackgroundKey() const` — returns `backgroundKey`.
- `getOutlineKey() const` — returns `outlineKey`.
- `getValueDisplayKey() const` — returns `valueDisplayKey`.
- `getOutlineWidth() const` — returns `outlineWidth`; `1.0f`. Drives both the box stroke and the value fill's inset (see Design reasoning).
- `isModulatable() const` — returns `modulatable`; unread today, confirmed groundwork.
- `isReverseValue() const` — returns `reverseValue`; unread today, confirmed groundwork.
- `getDragSensitivity() const` — returns `dragSensitivity`.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `backgroundKey`, `outlineKey`, `valueDisplayKey` *(private)* — single-state `StateColorType` roles.
- `outlineWidth` *(private)* — `float`; the box stroke width, also used as the value fill's inset.
- `modulatable`, `reverseValue` *(private)* — groundwork, unread.
- `dragSensitivity` *(private)* — pixels of drag for the full range.
- `fixedWidth`, `fixedHeight` *(private)* — the shared per-axis fixed-size fields (resizes plan §4.2).

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/BoxSliderVerticalConfig.h`](src/Graphics/Configs/Components/BoxSliderVerticalConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h`](src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.cpp`](src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.cpp)
