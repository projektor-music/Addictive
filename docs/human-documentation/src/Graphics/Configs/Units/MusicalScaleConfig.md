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

This is a **documented exception** to "every layout number is authored in a config", and it is worth being explicit about what the exception covers: what is not authored is a number that would *duplicate* a relationship. The fixed size is authored and the padding is authored — and the toggle's own side inset is authored too, on `ButtonTextConfig` rather than here, because it is that button's spacing rather than this unit's division.

**Its padding is its own key holding the same numbers as the tuning unit's, not a shared key.** The two must match — equal padding at equal authored heights is what puts their rows on one pitch — but sharing one key would make restyling one silently restyle the other, which rule 7 exists to prevent. The requirement is stated at both the key and the constructor parameter instead, and asserted by `MusicalScaleComponentTests` comparing the two content bands directly.

**One menu key serves both dropdowns.** Key and Scale differ only in the tree they are handed, which is per-instance content rather than style — the same rule that gives the output module's two toggles one key.

**The descriptor width left this config on 2026-09-11, and that is the second number missing on purpose.** It held `labelWidth = 48` while the tuning unit computed 56 from its own ratios, so the two stacked units were 8px apart at every width — the horizontal twin of exactly the drift the missing row height avoids. The column is now `TuningComponent::labelBandWidth()`, a pure static shared by both. *Rejected:* re-tuning the 48 to 56, which agrees at one width and drifts the moment either unit's padding changes. *Rejected:* one shared constant in `ConfigFactory`, which makes the two agree on a number rather than on a derivation, and cannot be swept across widths.

**48px is a feel value.** It clears "SCALE" at 14px Small with its 2px margin and leaves the menu trigger roughly 150px, which is what keeps a selected "Major (Ionian)" readable on the trigger itself. It is meant to be retuned.

## Testing

`ConfigFactoryTests` round-trips it, flipping `fixedWidth` — which is its only authored layout number left, since its rows are a division and its descriptor column is the tuning unit's. The field-by-field `operator==` is what makes that one flip check the whole struct.

## History & evolution

**Created 2026-09-05**, as Chapter 5 of the per-oscillator musical scale plan, alongside its component.

## Open questions / friction with Plugin-vision

- **Nothing enforces that its padding matches the tuning unit's.** A test compares the two resulting content bands, which catches a divergence — but the constraint lives in prose at three places rather than in a mechanism.
- **The shared descriptor column has been tried against one label set.** A longer descriptor, or a localised one, would need `TuningComponent`'s ratios retuned; nothing measures the text to find out, and the tuning unit's "Semitone" is what sets the floor.

## Reference

- `MusicalScaleConfig(MenuDropdownType menuKey, TextLabelStaticType descriptorKey, ButtonTextType toggleKey, StateColorType backgroundKey, StateColorType outlineKey, std::optional<int> fixedWidth, std::optional<int> fixedHeight, std::optional<EdgeType> paddingKey = std::nullopt)`
- `getMenuKey()` — shared by both dropdowns.
- `getDescriptorKey()` — shared by both static labels.
- `getToggleKey()` — the coarse-pitch toggle.
- `getBackgroundKey()` / `getOutlineKey()` — the box the unit draws around itself, `StateColorType` keys resolving to single-state roles (only `.getBase()` is ever read).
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
