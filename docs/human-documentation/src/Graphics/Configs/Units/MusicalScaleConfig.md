# MusicalScaleConfig

## Related docs
- Parent module doc: [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md).
- The component this configures: [`docs/human-documentation/src/Graphics/Units/MusicalScaleComponent.md`](docs/human-documentation/src/Graphics/Units/MusicalScaleComponent.md).
- The sibling whose row pitch it must match: [`docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md).
- The unit config that established the Graphics/Configs/Units/ placement rule: [`docs/human-documentation/src/Graphics/Configs/Units/OutputSectionConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/OutputSectionConfig.md).
- [`docs/conventions.md`](docs/conventions.md) → "Component and config architecture".

## Role
Layout and style data for a `MusicalScaleComponent`: the keys of the four widgets it builds, the colours of the box it draws around itself, its fixed size, and the width of its descriptor column.

## Design reasoning

**It lives in `Graphics/Configs/Units/` because its component lives in `Graphics/Units/`.** The unit is shared by every oscillator type rather than owned by one, so it is part of the reusable library and follows the library's own rule — the split [`OutputSectionConfig`](docs/human-documentation/src/Graphics/Configs/Units/OutputSectionConfig.md) established on 2026-09-03. `HarmonicEditorConfig` and `WaveformDisplayConfig` stay co-located with their components for the opposite reason: those are generator-specific.

**It deliberately authors NO row height, and that is the one number missing on purpose.** The unit's three rows are equal thirds of its own padded content, which is exactly how [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) divides its left column. Authoring a row height here would create a second source of truth for a relationship whose whole point is that the two stacked units line up: the rows would match on the day it was written and drift the first time either number was retuned alone. Sizing by division means they match by construction.

This is a **documented exception** to "every layout number is authored in a config", and it is worth being explicit that the exception is narrow: what is not authored is a number that would *duplicate* a relationship. `labelWidth` is authored, the fixed size is authored, and the padding is authored — and the toggle's own side inset is authored too, on `ButtonTextConfig` rather than here, because it is that button's spacing rather than this unit's division.

**Its padding is its own key holding the same numbers as the tuning unit's, not a shared key.** The two must match — equal padding at equal authored heights is what puts their rows on one pitch — but sharing one key would make restyling one silently restyle the other, which rule 7 exists to prevent. The requirement is stated at both the key and the constructor parameter instead, and asserted by `MusicalScaleComponentTests` comparing the two content bands directly.

**One menu key serves both dropdowns.** Key and Scale differ only in the tree they are handed, which is per-instance content rather than style — the same rule that gives the output module's two toggles one key.

**`labelWidth` is a pixel width rather than a ratio.** It is the horizontal counterpart of the row division: the rows decide how much height a control gets, this decides how much of a row goes to its descriptor. A ratio would resize the label's box without resizing the text inside it, and the descriptors are words — "KEY" and "SCALE" need the width their font needs. The tuning unit uses a ratio for its own descriptor column and keeps it as a local constant rather than in config, which is the older boundary; this authors the number because the unit's other two rows share it.

**48px is a feel value.** It clears "SCALE" at 14px Small with its 2px margin and leaves the menu trigger roughly 150px, which is what keeps a selected "Major (Ionian)" readable on the trigger itself. It is meant to be retuned.

## Testing

`ConfigFactoryTests` round-trips it, flipping `labelWidth` — which is its only authored layout number, since its rows are a division rather than an authored height. The field-by-field `operator==` is what makes that one flip check the whole struct.

## History & evolution

**Created 2026-09-05**, as Chapter 5 of the per-oscillator musical scale plan, alongside its component.

## Open questions / friction with Plugin-vision

- **Nothing enforces that its padding matches the tuning unit's.** A test compares the two resulting content bands, which catches a divergence — but the constraint lives in prose at three places rather than in a mechanism.
- **`labelWidth` has been tried against one label set.** A longer descriptor, or a localised one, would need it retuned; nothing measures the text to find out.

## Reference

- `MusicalScaleConfig(MenuDropdownType menuKey, TextLabelStaticType descriptorKey, ButtonTextType toggleKey, StateColorType backgroundKey, StateColorType outlineKey, int labelWidth, std::optional<int> fixedWidth, std::optional<int> fixedHeight, std::optional<EdgeType> paddingKey = std::nullopt)`
- `getMenuKey()` — shared by both dropdowns.
- `getDescriptorKey()` — shared by both static labels.
- `getToggleKey()` — the coarse-pitch toggle.
- `getBackgroundKey()` / `getOutlineKey()` — the box the unit draws around itself, `StateColorType` keys resolving to single-state roles (only `.getBase()` is ever read).
- `getLabelWidth()` — the descriptor column, taken off the left of each menu row.
- `getFixedWidth()` / `getFixedHeight()` — 200×60, authored against the 1300×700 reference, never derived from the window's runtime size.
- `getPaddingKey()` — the band inside the border the three rows are laid out within. Its vertical edges must match the tuning unit's.
- `operator==` — field-by-field, defaulted, for the round-trip test.

## Source files

**Primary:**
- [`src/Graphics/Configs/Units/MusicalScaleConfig.h`](src/Graphics/Configs/Units/MusicalScaleConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Units/MusicalScaleComponent.cpp`](src/Graphics/Units/MusicalScaleComponent.cpp)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Tests/UnitTests/ConfigFactoryTests.cpp`](src/Tests/UnitTests/ConfigFactoryTests.cpp)
