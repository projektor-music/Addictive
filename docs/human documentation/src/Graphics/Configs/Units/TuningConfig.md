# TuningConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Units/TuningConfig.h`](../../../../../../src/Graphics/Configs/Units/TuningConfig.h).
- [`PresetBrowserConfig.md`](PresetBrowserConfig.md) — the sibling Unit config with a purely compositional shape (no colour of its own); this file is the contrasting case.
- [`../Components/TextLabelDraggableConfig.md`](../Components/TextLabelDraggableConfig.md) — three of this config's four child keys point at that type.
- [`../../Units/TuningComponent.md`](../../Units/TuningComponent.md) — the component this styles.
- [`../_module.md`](../_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Style/layout data for `TuningComponent`: four child keys for its draggable/static text-label fields, plus one colour of its own for the box it draws around itself.

## Design reasoning

**Has exactly one colour field, unlike the fully compositional `PresetBrowserConfig`.** `outlineKey` exists because `TuningComponent` draws one thing itself (its own surrounding box) in addition to composing child widgets — a Unit config holds a colour field when, and only when, its component actually paints something beyond arranging children. Single-state role (only `.getBase()` read), same as every other non-interactive outline-only role in this codebase.

**Three separate `TextLabelDraggableType` keys for what's visually one field family.** `wholeFieldKey` (general integer fields), `wholeFieldOctaveKey` (finer sensitivity), and `decimalFieldKey` (coarse pitch) are three distinct keys rather than one shared key with per-instance overrides — because their drag sensitivity and decimal precision genuinely differ per field type, and those are config data, not per-instance constructor arguments (see `TextLabelDraggableConfig.md`).

## Reference

Every member of `TuningConfig`, one line each:

- `TuningConfig(wholeFieldKey, wholeFieldOctaveKey, decimalFieldKey, descriptorKey, outlineKey, fixedWidth, fixedHeight)` — constructs the value object.
- `getWholeFieldKey() const` — returns `wholeFieldKey`, for the general whole-number tuning fields.
- `getWholeFieldOctaveKey() const` — returns `wholeFieldOctaveKey`, for the octave field (finer sensitivity).
- `getDecimalFieldKey() const` — returns `decimalFieldKey`, for the fractional coarse-pitch field.
- `getDescriptorKey() const` — returns `descriptorKey`, the `TextLabelStaticType` key shared by every descriptor label.
- `getOutlineKey() const` — returns `outlineKey`, the unit's own box outline colour.
- `getFixedWidth() const` — returns `fixedWidth` (`std::optional<int>`, since resizes plan §4.2 — was a plain `int`); always set to `200` at the one real call site, an absolute constant authored against the 1300x700 reference, consumed by `TuningComponent::getFixedWidth()`.
- `getFixedHeight() const` — returns `fixedHeight`, same rule; always set to `60`. `TuningPanelComponent`'s interim internal split reads this directly (`*tuningComponent->getFixedHeight()`) rather than a literal.
- `wholeFieldKey`, `wholeFieldOctaveKey`, `decimalFieldKey` *(private)* — `TextLabelDraggableType` keys for the three field variants.
- `descriptorKey` *(private)* — `TextLabelStaticType` key shared by every descriptor label.
- `outlineKey` *(private)* — the unit's own box outline colour.
- `fixedWidth`, `fixedHeight` *(private)* — `std::optional<int>`, this unit's per-axis fixed size.
