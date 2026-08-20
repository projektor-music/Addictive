# BoxSliderHorizontalConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md) — the component this styles; covers `modulatable`/`reverseValue` as confirmed groundwork, and the correct Ctrl-modifier implementation.
- [`docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md) — the sibling config for the vertical variant; near-identical, see that file's own doc for what differs (the hardcoded 0..1 range lives on the component, not either config).
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Visual style data plus drag behaviour for [`BoxSliderHorizontalComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md): background/outline/value-bar colour roles, drag sensitivity, and forward flags for planned modulation-display/reversed-fill features. The value range itself is supplied by the caller at the component level, not stored here.

## Design reasoning

**`outlineWidth` is read twice per `paint()`, and that is the point of it being one field.** The box's stroke is drawn at this width and the value fill is then inset by the same amount, so the fill sits inside the outline rather than under it. Before 2026-07-26 both were the bare literal `1` in the component, which meant two independent numbers that merely happened to agree; the component now reads the field once into a local and uses it for both. Added in the four-config `outlineWidth` standardization pass (`docs/conventions.md` → "Standardized behavioral config fields"), authored at `1.0f` so nothing rendered changed.

**No font-size gap here — this widget doesn't render text at all**, unlike the button/label family. The "Standardized behavioral config fields" convention (`conventions.md`) doesn't apply to this config for that reason, not because it was overlooked.

**`modulatable`/`reverseValue` are confirmed deliberate groundwork**, same treatment as the per-axis fixed-size fields — see `BoxSliderHorizontalComponent.md`.

**Gained `marginKey` and `paddingKey` (2026-08-20)**, matching the shape the five `BaseComponent`-family configs already used. `ControlBoxSliderHorizontal` authors a real margin through it — the first on a widget that structurally could not have carried one before [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) existed. `paddingKey` is wired but unauthored: the slider has no inner content to inset yet.

## History & evolution

**The horizontal half of a `BoxSlider` → `BoxSliderHorizontal`/`BoxSliderVertical` split — directionality counts as a functional axis.** Rather than one configurable slider that takes an orientation flag, the project split by direction, the same single-functionality granularity principle behind `Button` → `ButtonText`/`ButtonIcon` (see [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)'s History). The component this styles *wraps* `juce::Slider` — and that wrap, unlike the bare-`Component` buttons/menus, was a deliberate developer decision to reuse "a lot of the boilerplate of a fully-functional slider already being in the JUCE base class," not an AI-delegated one.

**`modulatable`/`reverseValue` are deliberate groundwork**, unread today, kept for the planned modulation-display and reversed-fill features — the same capability-now-consumer-later posture as the per-axis fixed-size fields. The one interaction detail worth noting for the family: **Ctrl-drag for finer control is a reusable slider-level behavior**, and the developer expects a bypassable-0.5-snap (for panning) to become a sibling [`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md)-level affordance — reusable interaction primitives, not per-config values.

## Reference

Every member of `BoxSliderHorizontalConfig`, one line each, grouped by role.

**Constructor**
- `BoxSliderHorizontalConfig(backgroundKey, outlineKey, valueDisplayKey, outlineWidth, modulatable, reverseValue, dragSensitivity, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object; field order matches the member list below.

**Getters**
- `getBackgroundKey() const` — returns `backgroundKey`.
- `getOutlineKey() const` — returns `outlineKey`.
- `getValueDisplayKey() const` — returns `valueDisplayKey`.
- `getOutlineWidth() const` — returns `outlineWidth`; `1.0f`. Drives both the box stroke and the value fill's inset (see Design reasoning).
- `isModulatable() const` — returns `modulatable`; unread today, confirmed groundwork.
- `isReverseValue() const` — returns `reverseValue`; unread today, confirmed groundwork.
- `getDragSensitivity() const` — returns `dragSensitivity`; Ctrl multiplies it by `Constants::ctrlFineDragRatio` (implemented in the component, not this config — the ratio is plugin-wide, so it lives in `Constants.h` rather than being a field here).
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.

**Private members**
- `backgroundKey` — `StateColorType` key for the box's fill colour, single-state.
- `outlineKey` — `StateColorType` key for the box's outline colour, single-state.
- `outlineWidth` — `float`; the box stroke width, also used as the value fill's inset.
- `valueDisplayKey` — `StateColorType` key for the value bar's fill colour, single-state.
- `modulatable` — whether the slider shows its modulation affordance; groundwork.
- `reverseValue` — whether the value bar fills from the opposite end; groundwork.
- `dragSensitivity` — pixels of drag for the full range.
- `fixedWidth`, `fixedHeight` — the shared per-axis fixed-size fields (resizes plan §4.2).

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h`](src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.cpp`](src/Graphics/Components/BaseInteractiveSliderComponent.cpp)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp)
