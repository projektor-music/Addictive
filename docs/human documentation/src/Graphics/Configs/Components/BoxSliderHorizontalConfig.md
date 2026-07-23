# BoxSliderHorizontalConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h`](../../../../../../src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h).
- [`../../Components/InteractiveSlider/BoxSliderHorizontalComponent.md`](../../Components/InteractiveSlider/BoxSliderHorizontalComponent.md) — the component this styles; covers `modulatable`/`reverseValue` as confirmed groundwork, and the correct Ctrl-modifier implementation.
- [`BoxSliderVerticalConfig.md`](BoxSliderVerticalConfig.md) — the sibling config for the vertical variant; near-identical, see that file's own doc for what differs (the hardcoded 0..1 range lives on the component, not either config).
- [`../_module.md`](../_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Visual style data plus drag behaviour for `BoxSliderHorizontalComponent`: background/outline/value-bar colour roles, drag sensitivity, and forward flags for planned modulation-display/reversed-fill features. The value range itself is supplied by the caller at the component level, not stored here.

## Design reasoning

**No font-size gap here — this widget doesn't render text at all**, unlike the button/label family. The "Standardized behavioral config fields" convention (`conventions.md`) doesn't apply to this config for that reason, not because it was overlooked.

**`modulatable`/`reverseValue` are confirmed deliberate groundwork**, same treatment as the per-axis fixed-size fields — see `BoxSliderHorizontalComponent.md`.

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
