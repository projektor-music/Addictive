# ParameterPopupConfig

## Related docs
- The component it styles: [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md).
- Parent module doc: [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md).
- The child config its `valueKey` points at: [`docs/human-documentation/src/Graphics/Configs/Components/TextEntryConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/TextEntryConfig.md).
- The sibling Unit config with the same parent-holds-child-keys shape: [`docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md).
- [`docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) and [`docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) — the two shared types its keys resolve through.

## Role
Visual style data for a `ParameterPopupComponent`: two colour roles, the keys for its four children, an outline width, and its fixed size and box-model bands.

## Design reasoning

**Three label variants rather than one shared key**, because the three labels say different things and have to read differently: the name is the popup's title, the unit is a quiet annotation on the value, and the range is the dimmest thing in the box. One key would have made them one size and one colour, leaving the reader nothing to scan by. Their colour roles go down a deliberate ladder — `Text_header`, `Text_main`, `Text_alt` — so the eye lands on the name first, the value second and the range last, which is the order they are actually read in.

**Three distinct colours means three distinct role keys**, which is the naming rule's own branch: identical colours across a general key and its variants collapse to one shared role, and a variant needing its own colour keeps its full name plus the role suffix. Hence `ParameterPopupTextLabelStatic_Name_Text` and friends rather than one `ParameterPopupTextLabelStatic_Text`.

**The background is `Background_popup`, not one of the ordinary panel fills.** The popup floats over whatever it was raised from, so it has to read as being *in front of* that rather than as part of it — and that is the one role in the palette that already means exactly this.

**It carries no ratios.** How the popup divides itself into three rows is structure and stays as local constants in the component, the same split `TuningComponent` settled: a ratio says how a unit divides, where the box model owns how far things sit apart.

**Both fixed axes are expected to be set**, unlike most configs here where `std::nullopt` is the common case. A popup is *positioned* rather than laid out — nothing gives it a slot to flex into — so the raise path reads both and would fall back to the anchor's own size if either were unset.

**Sized for the widest thing it holds, which is the range line rather than the name.** `0.10 - 16000.00` on an envelope time is longer than any parameter name in the plugin, so the range row is what actually sets the width.

## History & evolution

**Created 2026-08-25** with its component, as part of building the plugin's typed parameter input. It has no predecessor — there was no popup to have styled.

**It is the second Unit config to hold a `TextEntryType` key**, and the first to hold three variants of one child type. Both are consequences of the popup being a composite of four children where the older Units are composites of two kinds.

## Open questions / friction with Plugin-vision

- **A second section is expected below the value row.** The vision's I5 popup hosts the parameter's full modulator list, and the trigger decision means a per-control context menu has to live here too. Neither has a key or a ratio yet, and the layout is arranged only so that adding them will not move the value row.
- **`marginKey` is present and unset**, which is the one field here with no current purpose: a floating popup has no sibling to sit apart from. It exists for uniformity with every other config in the tree, which is a weaker justification than the padding key has — that one is load-bearing.
- **The fixed size is authored against the widest range string that exists today.** A parameter with a longer range line, or a longer name, would overflow rather than resize the popup, and nothing checks for that — the widest-value screenshot baselines cover the fields, not this.

## Reference

- `ParameterPopupConfig(backgroundKey, outlineKey, nameKey, unitKey, rangeKey, valueKey, outlineWidth, fixedWidth, fixedHeight, paddingKey = std::nullopt, marginKey = std::nullopt)` — constructs the value object.
- `getBackgroundKey() const` — the fill behind the whole popup.
- `getOutlineKey() const` — the border drawn around it.
- `getNameKey() const` — the `TextLabelStaticType` key for the parameter's name.
- `getUnitKey() const` — the key for the unit label beside the value field.
- `getRangeKey() const` — the key for the range hint.
- `getValueKey() const` — the `TextEntryType` key for the editable value field.
- `getOutlineWidth() const` — outline stroke width in pixels.
- `getFixedWidth() / getFixedHeight() const` — per-axis fixed size; both normally set.
- `getPaddingKey() / getMarginKey() const` — the two box-model bands, or `std::nullopt`.
- `bool operator==(const ParameterPopupConfig&) const = default` — field-by-field, for the `ConfigFactory` round-trip test.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Units/ParameterPopupConfig.h`](src/Graphics/Configs/Units/ParameterPopupConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Units/ParameterPopupComponent.h`](src/Graphics/Units/ParameterPopupComponent.h)
- [`src/Graphics/Units/ParameterPopupComponent.cpp`](src/Graphics/Units/ParameterPopupComponent.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/Components/TextEntryConfig.h`](src/Graphics/Configs/Components/TextEntryConfig.h)
- [`src/Graphics/Configs/Units/TuningConfig.h`](src/Graphics/Configs/Units/TuningConfig.h)
