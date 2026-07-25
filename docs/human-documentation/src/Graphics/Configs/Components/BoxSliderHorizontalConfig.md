# BoxSliderHorizontalConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md) — the component this styles; covers `modulatable`/`reverseValue` as confirmed groundwork, and the correct Ctrl-modifier implementation.
- [`docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md) — the sibling config for the vertical variant; near-identical, see that file's own doc for what differs (the hardcoded 0..1 range lives on the component, not either config).
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Visual style data plus drag behaviour for [`BoxSliderHorizontalComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md): background/outline/value-bar colour roles, drag sensitivity, and forward flags for planned modulation-display/reversed-fill features. The value range itself is supplied by the caller at the component level, not stored here.

## Design reasoning

**No font-size gap here — this widget doesn't render text at all**, unlike the button/label family. The "Standardized behavioral config fields" convention (`conventions.md`) doesn't apply to this config for that reason, not because it was overlooked.

**`modulatable`/`reverseValue` are confirmed deliberate groundwork**, same treatment as the per-axis fixed-size fields — see `BoxSliderHorizontalComponent.md`.

## History & evolution

**The horizontal half of a `BoxSlider` → `BoxSliderHorizontal`/`BoxSliderVertical` split — directionality counts as a functional axis.** Rather than one configurable slider that takes an orientation flag, the project split by direction, the same single-functionality granularity principle behind `Button` → `ButtonText`/`ButtonIcon` (see [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)'s History). The component this styles *wraps* `juce::Slider` — and that wrap, unlike the bare-`Component` buttons/menus, was a deliberate developer decision to reuse "a lot of the boilerplate of a fully-functional slider already being in the JUCE base class," not an AI-delegated one.

**`modulatable`/`reverseValue` are deliberate groundwork**, unread today, kept for the planned modulation-display and reversed-fill features — the same capability-now-consumer-later posture as the per-axis fixed-size fields. The one interaction detail worth noting for the family: **Ctrl-drag for finer control is a reusable slider-level behavior**, and the developer expects a bypassable-0.5-snap (for panning) to become a sibling [`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md)-level affordance — reusable interaction primitives, not per-config values.

## Reference

Every member of `BoxSliderHorizontalConfig`, one line each:

- `BoxSliderHorizontalConfig(backgroundKey, outlineKey, valueDisplayKey, modulatable, reverseValue, dragSensitivity, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object; field order matches the member list below.
- `getBackgroundKey() const` — returns `backgroundKey`.
- `getOutlineKey() const` — returns `outlineKey`.
- `getValueDisplayKey() const` — returns `valueDisplayKey`.
- `isModulatable() const` — returns `modulatable`; unread today, confirmed groundwork.
- `isReverseValue() const` — returns `reverseValue`; unread today, confirmed groundwork.
- `getDragSensitivity() const` — returns `dragSensitivity`; Ctrl uses 4× of this value (implemented in the component, not this config).
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `backgroundKey` *(private)* — `StateColorType` key for the box's fill colour, single-state.
- `outlineKey` *(private)* — `StateColorType` key for the box's outline colour, single-state.
- `valueDisplayKey` *(private)* — `StateColorType` key for the value bar's fill colour, single-state.
- `modulatable` *(private)* — whether the slider shows its modulation affordance; groundwork.
- `reverseValue` *(private)* — whether the value bar fills from the opposite end; groundwork.
- `dragSensitivity` *(private)* — pixels of drag for the full range.
- `fixedWidth`, `fixedHeight` *(private)* — the shared per-axis fixed-size fields (resizes plan §4.2).

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h`](src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.cpp`](src/Graphics/Components/BaseInteractiveSliderComponent.cpp)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp)
