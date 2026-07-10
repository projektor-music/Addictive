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

- `PresetBrowserConfig(buttonIconKey, menuDropdownKey, fixedWidth, fixedHeight, verticalOffset)` — constructs the value object.
- `getButtonIconKey() const` — returns `buttonIconKey`; parent-holds-child-key, same pattern as `HeaderConfig`.
- `getMenuDropdownKey() const` — returns `menuDropdownKey`; parent-holds-child-key, same pattern as `HeaderConfig`.
- `getFixedWidth() const` — returns `fixedWidth` (`std::optional<int>` since resizes plan §4.2 — was a plain `int`); the unit's own layout-fit description for whatever hosts it, an absolute pixel constant authored against the 1300×700 reference, never derived from the live window size. Both real call sites always set it (300/500), so callers today still dereference unconditionally.
- `getFixedHeight() const` — returns `fixedHeight`, same rule. Set to 28 at both `ConfigFactory.cpp` call sites, the value the screenshot harness had been hardcoding per-entry and the nominal height of both real host rows (tab row, header row).
- `getVerticalOffset() const` — returns `verticalOffset`; symmetric top/bottom inset within the host's area.
- `buttonIconKey` *(private)* — shared style key for the back/forward/menu buttons.
- `menuDropdownKey` *(private)* — style key for the preset-name dropdown.
- `fixedWidth` *(private)* — `std::optional<int>` fixed pixel width the browser occupies within its host.
- `fixedHeight` *(private)* — `std::optional<int>` fixed pixel height the browser keeps.
- `verticalOffset` *(private)* — symmetric top/bottom inset in pixels.
