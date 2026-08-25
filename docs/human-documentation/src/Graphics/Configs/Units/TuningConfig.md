# TuningConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md) — the sibling Unit config with a purely compositional shape (no colour of its own); this file is the contrasting case.
- [`docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) — three of this config's four child keys point at that type.
- [`docs/human-documentation/src/Graphics/Units/TuningComponent.md`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) — the component this styles.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Style/layout data for [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md): four child keys for its draggable/static text-label fields, plus one colour of its own for the box it draws around itself.

## Design reasoning

**Has two colour fields since 2026-08-08 — it had exactly one before that.** `outlineKey` and `backgroundKey` both exist because `TuningComponent` paints its own surface in addition to composing child widgets: a Unit config holds a colour field when, and only when, its component actually paints something beyond arranging children. **`backgroundKey` closed a real gap rather than adding polish** — the unit drew an outline around a box it never filled, so whatever sat behind it showed through the middle (Chapter 6.2(b)). Both are single-state roles (only `.getBase()` read), same as every other non-interactive config. Contrast [`PresetBrowserConfig`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md), which was the fully-compositional counterexample until it gained a background field on the same day.

**Two `TextLabelDraggableType` keys for what's visually one field family — it was three until 2026-08-24.** `fieldKey` (every field but octave) and `octaveFieldKey` are distinct keys rather than one shared key with per-instance overrides, because their drag sensitivity genuinely differs and that is config data, not a per-instance constructor argument (see [`docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md)).

**The third key, `decimalFieldKey`, is gone, and the remaining two were renamed with it.** It pointed at `TuningTextLabelDraggable_CoarsePitch`, which existed for one reason: to print two decimals where the general key printed none. When decimal places moved onto the parameter, that key became identical to the general one and both it and this field went. The rename matters as much as the removal: `wholeFieldKey` was named after the whole-number/decimal distinction that had just disappeared, and it now also serves the *fractional* coarse-pitch field — so leaving the name would have been knowingly wrong. `fieldKey`/`octaveFieldKey` name what actually distinguishes them, which is sensitivity.

## History & evolution

**Gained its fixed-size fields by migration from the component (`a21a62e`/`e1ec39f`, 2026-07-09).** `fixedWidth = 200` / `fixedHeight = 60` were not authored here originally — they moved *out* of `TuningComponent` (its deleted `defaultWidth`/`defaultHeight` host hints) and into this config as absolute pixel constants against the 1300×700 reference, so the config, not the component, is the source of truth for the unit's size (see [`docs/human-documentation/src/Graphics/Units/TuningComponent.md`](docs/human-documentation/src/Graphics/Units/TuningComponent.md)'s History). `getWidth()` was renamed `getFixedWidth()` in the same effort for uniformity with [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).

**The fields became `std::optional<int>` in the per-axis-fixed-size refactor (`3bd0dec`, 2026-07-10, resizes §4.2).** They started as plain `int`s (and briefly as a whole-component `bool resizes` flag project-wide); the optional pair is the shape that lets an axis flex independently — the same reversal traced in [`docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md)'s History. `TuningConfig` was, alongside `PresetBrowserConfig`, one of only two `Units/` configs affected.

## Reference

Every member of `TuningConfig`, one line each:

- `TuningConfig(fieldKey, octaveFieldKey, descriptorKey, backgroundKey, outlineKey, fixedWidth, fixedHeight, paddingKey)` — constructs the value object. `paddingKey` defaults to `std::nullopt`.
- `getFieldKey() const` — returns `fieldKey`, for every tuning field but octave — semitone, cent, coarse pitch and frequency offset alike.
- `getOctaveFieldKey() const` — returns `octaveFieldKey`, for the octave field, whose drag sensitivity differs.
- `getDescriptorKey() const` — returns `descriptorKey`, the `TextLabelStaticType` key shared by every descriptor label.
- `getBackgroundKey() const` — returns `backgroundKey`, the fill drawn inside the same box as the outline. Added 2026-08-08.
- `getOutlineKey() const` — returns `outlineKey`, the unit's own box outline colour.
- `getFixedWidth() const` — returns `fixedWidth` (`std::optional<int>`, since resizes plan §4.2 — was a plain `int`); always set to `200` at the one real call site, an absolute constant authored against the 1300x700 reference, consumed by `TuningComponent::getFixedWidth()`.
- `getFixedHeight() const` — returns `fixedHeight`, same rule; always set to `60`. [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md)'s interim internal split reads this directly (`*tuningComponent->getFixedHeight()`) rather than a literal.
- `fieldKey`, `octaveFieldKey` *(private)* — `TextLabelDraggableType` keys for the two field variants.
- `descriptorKey` *(private)* — `TextLabelStaticType` key shared by every descriptor label.
- `backgroundKey` *(private)* — the unit's own surface fill.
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
- [`src/Generate/Overtone/TuningPanelComponent.h`](src/Generate/Overtone/TuningPanelComponent.h)
- [`src/Generate/Overtone/TuningPanelComponent.cpp`](src/Generate/Overtone/TuningPanelComponent.cpp)
