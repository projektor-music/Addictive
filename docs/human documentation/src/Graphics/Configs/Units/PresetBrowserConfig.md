# PresetBrowserConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Units/PresetBrowserConfig.h`](../../../../../../src/Graphics/Configs/Units/PresetBrowserConfig.h).
- [`../Components/HeaderConfig.md`](../Components/HeaderConfig.md) — this config follows the same two patterns `HeaderConfig` established: parent-holds-child-key for its buttons/dropdown, and child-describes-its-own-layout-fit (`fixedWidth`/`fixedHeight`/`verticalOffset`) for whatever hosts it.
- [`../../Units/PresetBrowserComponent.md`](../../Units/PresetBrowserComponent.md) — the component this styles.
- [`TuningConfig.md`](TuningConfig.md) — the sibling Unit config with a colour field of its own; this file is the purely-compositional contrasting case.
- [`../_module.md`](../_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](../../../../../overviews/2026-07-04_future-architecture-snapshot.md) — the `IconManager` proposal; `PresetBrowserComponent.cpp` hardcodes its back/forward/menu icon glyphs as raw Phosphor codepoint literals (`0xE138`, `0xE13A`, `0xE2F0`), another concrete instance of the problem that idea would fix.

## Role
Style/layout data for `PresetBrowserComponent`: the shared icon-button key for its back/forward/menu buttons, the dropdown key for the preset-name menu, and how the whole unit wants to be sized by its host.

## Design reasoning

**Holds zero colour fields of its own — a purely compositional config.** Unlike every `Components/` config, `PresetBrowserConfig` has no `backgroundKey`/`outlineKey` of any kind; its entire visual identity comes from the `ButtonIconType`/`MenuDropdownType` keys it holds. This matches `PresetBrowserComponent::paint()` itself being empty — the unit draws nothing of its own, it only arranges children. This is the general shape a `Units/`-level config takes when its component is pure composition (see `TuningConfig.md` for a unit that draws one thing itself and does have a colour field).

## Reference

Every member of `PresetBrowserConfig`, one line each:

- `PresetBrowserConfig(buttonIconKey, menuDropdownKey, fixedWidth, fixedHeight, verticalOffset, resizes)` — constructs the value object.
- `getButtonIconKey() const` — returns `buttonIconKey`; parent-holds-child-key, same pattern as `HeaderConfig`.
- `getMenuDropdownKey() const` — returns `menuDropdownKey`; parent-holds-child-key, same pattern as `HeaderConfig`.
- `getFixedWidth() const` — returns `fixedWidth`; the unit's own layout-fit description for whatever hosts it. Renamed from `getWidth()` 2026-07-09 (resizes plan, Chapter 1) to pair with the new `getFixedHeight()` and match the `isResizable()`-paired naming `TuningConfig`/`BaseComponent` use — both values are absolute pixel constants authored against the 1300×700 reference, never derived from the live window size.
- `getFixedHeight() const` — returns `fixedHeight`; added 2026-07-09 (resizes plan, Chapter 1) — this config had `width` but no `height`, a known documented inconsistency. Set to 28 at both `ConfigFactory.cpp` call sites, the value the screenshot harness had been hardcoding per-entry and the nominal height of both real host rows (tab row, header row).
- `getVerticalOffset() const` — returns `verticalOffset`; symmetric top/bottom inset within the host's area.
- `isResizable() const` — returns `resizable`; added 2026-07-04 (`docs/plans/2026-07-04_state-color-config-refactor.md` Phase 3.3) — this config had been missing the `resizable`/`isResizable()` field every other config carries, an isolated omission now fixed to match `TuningConfig`'s shape. Both `ConfigFactory.cpp` call sites currently pass `false`, matching `TuningConfig`'s own unconsumed-groundwork default; nothing reads it yet — its first real consumer is `PresetBrowserComponent`'s `BaseComponent` migration, the next step of the active resizes plan (Chapter 1).
- `buttonIconKey` *(private)* — shared style key for the back/forward/menu buttons.
- `menuDropdownKey` *(private)* — style key for the preset-name dropdown.
- `fixedWidth` *(private)* — fixed pixel width the browser occupies within its host.
- `fixedHeight` *(private)* — fixed pixel height the browser keeps while non-resizable.
- `verticalOffset` *(private)* — symmetric top/bottom inset in pixels.
- `resizable` *(private)* — the shared `resizes` flag; see `isResizable()` above.
