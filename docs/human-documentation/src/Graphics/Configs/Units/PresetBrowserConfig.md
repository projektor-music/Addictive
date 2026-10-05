# PresetBrowserConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md) — this config follows the same two patterns `HeaderConfig` established: parent-holds-child-key for its buttons/dropdown, and child-describes-its-own-layout-fit (`fixedWidth`/`fixedHeight`) for whatever hosts it.
- [`docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md) — the component this styles.
- [`docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md) — the sibling Unit config with a colour field of its own; this file is the purely-compositional contrasting case.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](docs/overviews/2026-07-04_future-architecture-snapshot.md) — the `IconManager` proposal; `PresetBrowserComponent.cpp` hardcodes its back/forward/menu icon glyphs as raw Phosphor codepoint literals (`0xE138`, `0xE13A`, `0xE2F0`), another concrete instance of the problem that idea would fix.

## Role
Style/layout data for [`PresetBrowserComponent`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md): the shared icon-button key for its back/forward/menu buttons, the dropdown key for the preset-name menu, and how the whole unit wants to be sized by its host.

## Design reasoning

**It held zero colour fields until 2026-08-08, and now holds exactly one.** For most of its life `PresetBrowserConfig` was purely compositional — no `backgroundKey`/`outlineKey` at all, its whole visual identity coming from the `ButtonIconType`/`MenuDropdownType` keys it holds, matching a `PresetBrowserComponent::paint()` that was empty. **`backgroundKey` broke that** (Chapter 6.4): the browser now fills its own border box, because "the background" a user saw was really each child painting its own bounds, so the gaps between them showed the host straight through. It is now the same shape as `TuningConfig` — a unit that draws one thing itself and therefore has one colour field — rather than the pure-composition shape it used to illustrate.

## History & evolution

**Repaired a convention gap, then had the repair superseded within a week — worth keeping precisely for that.** At 2026-07-04 (`9e5666e`) `PresetBrowserConfig` had **no `resizable` field at all** — an isolated omission against the then-current convention ([`TuningConfig`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md), the only other `Units/` config, already had it), not a systemic `Units/` gap. It was fixed by mirroring `TuningConfig`'s exact shape. Six days later (`3bd0dec`, 2026-07-10) both were superseded when the whole-component `bool resizes` flag gave way to per-axis `std::optional<int>` `fixedWidth`/`fixedHeight` (resizes §4.2, the reversal traced in [`docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md)'s History). So this config shows a convention being repaired and then replaced in the same week.

**`fixedHeight = 28` and `fixedWidth` migrated in from elsewhere (`a21a62e`/`e1ec39f`, 2026-07-09).** `28` was the value [`ScreenshotTestRunner`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md) had been hardcoding per entry — and the nominal height of both real host rows (tab row, header row) — so the config became the single source the test harness now reads instead of a duplicate constant. The widths (300/500) are absolute pixels against the 1300×700 reference. This is the same "component/harness stops owning its own size, the config owns it" direction as [`docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md)'s migration.

**`gap` lived here for four days, 2026-07-26 → 2026-07-30.** It arrived as a straightforward centralization — a `constexpr` local in `PresetBrowserComponent::resized()` promoted to a config field, since a spacing number is exactly the kind of thing the config system is meant to own. It was deleted again when the [`EdgeConfig`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) box model landed, because the concept turned out to belong one level *down* rather than here: spacing between children is each child's own margin, not a number the parent holds and applies on their behalf. `ButtonIconConfig` and `MenuDropdownConfig` each gained a `marginKey`, and the browser's `resized()` lost its spacing arithmetic entirely.

Worth keeping as a shape rather than a mistake: centralizing a value onto the nearest config is the right first move, and finding it belongs to the children instead is only visible once something tries to *use* it uniformly. The intermediate step was not wasted — it is what made the number visible enough to question.

**`verticalOffset` became a `marginKey` on 2026-08-07, completing a conversion that had been left half-done.** The `gap` change above moved spacing *between the children* onto the children. It did not touch the browser's own inset within its host, which stayed a `verticalOffset` int that **the host read and applied itself** — `HeaderComponent` and `PluginEditor` both did `area.reduce(0, presetConfig.getVerticalOffset())` before `setBounds`. So for a week the browser had margins on its children and a hand-rolled offset on itself, and "is the preset browser converted?" had no clean answer.

**Why the old direction was wrong, stated as the general rule:** a component's own inset belongs to that component, not to whoever hosts it. Under `verticalOffset` every host had to know to apply it, and a host that forgot would silently render the browser too large — which is exactly what the isolated screenshot baseline had been showing for weeks, since the test harness is a "host" that never called `reduce()`. As a margin the browser insets itself, so every host is correct by default and the harness renders what the real UI renders.

The two configs answer differently and that is the point: the header-hosted browser carries `PresetBrowserComponent_Margin` = `EdgeConfig(0, 2)`, while `PresetBrowserComponentMain` carries `std::nullopt` — it filled its host's full height already, and `std::nullopt` says "no margin" outright rather than authoring a zero-valued key to mean the same thing.

**Verified as a genuine no-op where it counts:** every *hosted* render stayed at 0.00% — both headers, all panels, the tab row. Only the isolated widget baseline moved, and it moved toward the truth.

## Reference

Every member of `PresetBrowserConfig`, one line each:

- `PresetBrowserConfig(backgroundKey, buttonIconKey, menuDropdownKey, fixedWidth, fixedHeight, marginKey)` — constructs the value object. `marginKey` defaults to `std::nullopt`.
- `getBackgroundKey() const` — returns `backgroundKey`; the fill behind the whole strip, spanning buttons and dropdown together. Added 2026-08-08.
- `getButtonIconKey() const` — returns `buttonIconKey`; parent-holds-child-key, same pattern as [`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md).
- `getMenuDropdownKey() const` — returns `menuDropdownKey`; parent-holds-child-key, same pattern as `HeaderConfig`.
- `getFixedWidth() const` — returns `fixedWidth` (`std::optional<int>` since resizes plan §4.2 — was a plain `int`); the unit's own layout-fit description for whatever hosts it, an absolute pixel constant authored against the 1300×700 reference, never derived from the live window size. Both real call sites always set it (300/500), so callers today still dereference unconditionally.
- `getFixedHeight() const` — returns `fixedHeight`, same rule. Set to 28 at both [`ConfigFactory.cpp`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) call sites, the value the screenshot harness had been hardcoding per-entry and the nominal height of both real host rows (tab row, header row).
- No `gap` field. It existed from 2026-07-26 to 2026-07-30 only — see History.
- `getMarginKey() const` — returns `marginKey` (`std::optional<ConfigKeys::EdgeType>`); the browser's own inset within its host, replacing `verticalOffset` on 2026-08-07 — see History.
- `backgroundKey` *(private)* — `ConfigKeys::StateColorType`; `PresetBrowserComponent_Background` for both keys.
- `buttonIconKey` *(private)* — shared style key for the back/forward/menu buttons.
- `menuDropdownKey` *(private)* — style key for the preset-name dropdown.
- `fixedWidth` *(private)* — `std::optional<int>` fixed pixel width the browser occupies within its host.
- `fixedHeight` *(private)* — `std::optional<int>` fixed pixel height the browser keeps.
- `marginKey` *(private)* — `std::optional<ConfigKeys::EdgeType>`; `PresetBrowserComponent_Margin` for the header-hosted key, `std::nullopt` for `...Main`.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Units/PresetBrowserConfig.h`](src/Graphics/Configs/Units/PresetBrowserConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/Components/HeaderConfig.h`](src/Graphics/Configs/Components/HeaderConfig.h)
- [`src/Graphics/Units/PresetBrowserComponent.h`](src/Graphics/Units/PresetBrowserComponent.h)
- [`src/Graphics/Units/PresetBrowserComponent.cpp`](src/Graphics/Units/PresetBrowserComponent.cpp)
- [`src/Tests/ScreenshotTestRunner.h`](src/Tests/ScreenshotTestRunner.h)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)
- [`src/Graphics/Configs/Units/TuningConfig.h`](src/Graphics/Configs/Units/TuningConfig.h)

## Manual button (2026-10-05)

- The manual button moved into the preset browser so every header's manual button sits and looks the same.
