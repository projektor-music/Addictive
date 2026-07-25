# TuningConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md) — the sibling Unit config with a purely compositional shape (no colour of its own); this file is the contrasting case.
- [`docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) — three of this config's four child keys point at that type.
- [`docs/human-documentation/src/Graphics/Units/TuningComponent.md`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) — the component this styles.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Style/layout data for [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md): four child keys for its draggable/static text-label fields, plus one colour of its own for the box it draws around itself.

## Design reasoning

**Has exactly one colour field, unlike the fully compositional [`PresetBrowserConfig`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md).** `outlineKey` exists because `TuningComponent` draws one thing itself (its own surrounding box) in addition to composing child widgets — a Unit config holds a colour field when, and only when, its component actually paints something beyond arranging children. Single-state role (only `.getBase()` read), same as every other non-interactive outline-only role in this codebase.

**Three separate `TextLabelDraggableType` keys for what's visually one field family.** `wholeFieldKey` (general integer fields), `wholeFieldOctaveKey` (finer sensitivity), and `decimalFieldKey` (coarse pitch) are three distinct keys rather than one shared key with per-instance overrides — because their drag sensitivity and decimal precision genuinely differ per field type, and those are config data, not per-instance constructor arguments (see `TextLabelDraggableConfig.md`).

## History & evolution

**Gained its fixed-size fields by migration from the component (`a21a62e`/`e1ec39f`, 2026-07-09).** `fixedWidth = 200` / `fixedHeight = 60` were not authored here originally — they moved *out* of `TuningComponent` (its deleted `defaultWidth`/`defaultHeight` host hints) and into this config as absolute pixel constants against the 1300×700 reference, so the config, not the component, is the source of truth for the unit's size (see [`docs/human-documentation/src/Graphics/Units/TuningComponent.md`](docs/human-documentation/src/Graphics/Units/TuningComponent.md)'s History). `getWidth()` was renamed `getFixedWidth()` in the same effort for uniformity with [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).

**The fields became `std::optional<int>` in the per-axis-fixed-size refactor (`3bd0dec`, 2026-07-10, resizes §4.2).** They started as plain `int`s (and briefly as a whole-component `bool resizes` flag project-wide); the optional pair is the shape that lets an axis flex independently — the same reversal traced in [`docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md)'s History. `TuningConfig` was, alongside `PresetBrowserConfig`, one of only two `Units/` configs affected.

## Reference

Every member of `TuningConfig`, one line each:

- `TuningConfig(wholeFieldKey, wholeFieldOctaveKey, decimalFieldKey, descriptorKey, outlineKey, fixedWidth, fixedHeight)` — constructs the value object.
- `getWholeFieldKey() const` — returns `wholeFieldKey`, for the general whole-number tuning fields.
- `getWholeFieldOctaveKey() const` — returns `wholeFieldOctaveKey`, for the octave field (finer sensitivity).
- `getDecimalFieldKey() const` — returns `decimalFieldKey`, for the fractional coarse-pitch field.
- `getDescriptorKey() const` — returns `descriptorKey`, the `TextLabelStaticType` key shared by every descriptor label.
- `getOutlineKey() const` — returns `outlineKey`, the unit's own box outline colour.
- `getFixedWidth() const` — returns `fixedWidth` (`std::optional<int>`, since resizes plan §4.2 — was a plain `int`); always set to `200` at the one real call site, an absolute constant authored against the 1300x700 reference, consumed by `TuningComponent::getFixedWidth()`.
- `getFixedHeight() const` — returns `fixedHeight`, same rule; always set to `60`. [`TuningPanelComponent`](docs/human-documentation/src/Generators/OvertoneGenerator/TuningPanelComponent.md)'s interim internal split reads this directly (`*tuningComponent->getFixedHeight()`) rather than a literal.
- `wholeFieldKey`, `wholeFieldOctaveKey`, `decimalFieldKey` *(private)* — `TextLabelDraggableType` keys for the three field variants.
- `descriptorKey` *(private)* — `TextLabelStaticType` key shared by every descriptor label.
- `outlineKey` *(private)* — the unit's own box outline colour.
- `fixedWidth`, `fixedHeight` *(private)* — `std::optional<int>`, this unit's per-axis fixed size.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Units/TuningConfig.h`](src/Graphics/Configs/Units/TuningConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Configs/Units/PresetBrowserConfig.h`](src/Graphics/Configs/Units/PresetBrowserConfig.h)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)
- [`src/Generators/OvertoneGenerator/TuningPanelComponent.h`](src/Generators/OvertoneGenerator/TuningPanelComponent.h)
- [`src/Generators/OvertoneGenerator/TuningPanelComponent.cpp`](src/Generators/OvertoneGenerator/TuningPanelComponent.cpp)
