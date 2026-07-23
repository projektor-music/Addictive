# HeaderComponent

## Related docs
- **Source**: [`src/Graphics/Components/General/HeaderComponent.h`](../../../../../../src/Graphics/Components/General/HeaderComponent.h) / [`.cpp`](../../../../../../src/Graphics/Components/General/HeaderComponent.cpp).
- [`_module.md`](../_module.md) — the shared Components/ reasoning (self-resolving keys, near-identical-widgets-stay-separate) this file builds on.
- [`PanelComponent.md`](PanelComponent.md) — the owning component; `floating`/`minimized` are `PanelComponent`'s state, pushed down here via `setFloating()`.
- [`../../Configs/Components/HeaderConfig.md`](../../Configs/Components/HeaderConfig.md) — the config this component styles from.
- [`docs/conventions.md`](../../../../../conventions.md) → "Config data vs. component state" and "Parent/child data flow" — the mechanical spec for the push-down pattern and why `PanelComponent` reads `HeaderConfig::getHeight()` to size its header strip.
- [`docs/glossary.md`](../../../../../glossary.md) — **Key**, **Config** terms; `closeButtonKey`/`minimizeButtonKey`/`presetBrowserKey` all follow the optional-key-means-presence pattern.
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](../../../../../overviews/2026-07-04_future-architecture-snapshot.md) §2 "IconManager" — the planned fix backing the close/minimize migration noted below.

## Role
Renders a panel's title bar and hosts its optional close/minimize buttons and preset browser, driven entirely by `HeaderConfig` plus `floating`/state pushed in from the owning `PanelComponent`.

## Design reasoning

**The floating vs. docked decorative-bar styles are a deliberate visual signal, not a performance shortcut.** `paint()` calls one of two very different renderers depending on `floating`: `drawHeaderBars` (a gradient fill, five lines with sine-varying opacity, and edge glow) for a docked header, or `drawHeaderBarsFloating` (a plain repeating dashed line, no gradient or glow) for a floating one. The simpler floating style is intentional — it's meant to visually read as "this window is now floating/detached," distinct from a docked panel's normal look, rather than being a cheaper render path chosen because a floating window repaints more often during dragging.

**close/minimize are `ButtonTextComponent`s with hardcoded "X"/"-" glyphs — a known migration candidate, not a permanent choice.** This predates `ButtonIconComponent` (added in the icon-button system work). Now that icon buttons exist as a sibling widget family, close/minimize are expected to migrate to `ButtonIconComponent` once suitable icon assets exist for them — flagged below rather than changed now, since it's a cross-cutting asset/config change, not a doc-session-scoped fix.

## Open questions / friction with Plugin-vision

- **Migrate close/minimize buttons from `ButtonTextComponent` to `ButtonIconComponent`** once icon assets for them exist, to match the rest of the header's icon-button-driven controls (randomize, manual, etc. per `docs/overviews/2026-07-04_future-architecture-snapshot.md`'s header component list) instead of staying the pre-icon-system leftover.
- **That migration should target the future `IconManager`, not a raw hardcoded glyph.** See the `IconManager` entry in `docs/overviews/2026-07-04_future-architecture-snapshot.md` §2 — the plan is for icons to be resolved by key through a manager (which internally fetches from `FontManager`) rather than passed as a hardcoded `juce::String` codepoint at each construction site, the same scattered-values-to-single-manager pattern already applied to colors and fonts. Not yet studied as a concrete redesign; close/minimize migrating straight to a raw icon literal (skipping `IconManager`) would just recreate the same hardcoding problem one level later.

## Reference

Every member of `HeaderComponent`, one line each:

- `explicit HeaderComponent(ConfigKeys::HeaderType key)` — resolves `HeaderConfig`; builds `closeButton`/`minimizeButton`/`presetBrowser` only for the keys `HeaderConfig` actually supplies.
- `~HeaderComponent() override` — empty; default member teardown.
- `std::function<void()> onClose` / `onMinimize` — callbacks fired by the close/minimize buttons; `PanelComponent` wires these to its own `close()`/`minimize()`.
- `int getHeaderHeight() const` — returns `HeaderConfig::getHeight()`; `PanelComponent` reads this to size the header strip before the header draws itself.
- `void setFloating(bool shouldFloat)` — pushed in by the owning `PanelComponent`; sets `floating` and repaints (see Design reasoning in `PanelComponent.md`).
- `void paint(juce::Graphics&) override` — sets the title font (italic or not per `config.isItalic()`), draws the outline lines, dispatches to `drawHeaderBars`/`drawHeaderBarsFloating`, then draws the title text.
- `void resized() override` — lays out close/minimize/presetBrowser right-to-left using `getHeaderHeight()` as the square button size.
- `const HeaderConfig& config` *(private)* — resolved style data.
- `bool floating` *(private)* — pushed in from `PanelComponent`; drives which decorative-bar renderer `paint()` uses.
- `std::unique_ptr<ButtonTextComponent> closeButton`, `minimizeButton` *(private)* — built only if their optional key is present.
- `std::unique_ptr<PresetBrowserComponent> presetBrowser` *(private)* — built only if `presetBrowserKey` is present.
- `void drawHeaderBarsFloating(juce::Graphics&, int x, int width, int height) const` *(private)* — the simpler dashed-line style used while floating.
- `void drawHeaderBars(juce::Graphics&, int x, int y, int width, int height) const` *(private)* — the gradient + five-line + edge-glow style used while docked.
- `int rightReservedWidth() const` *(private)* — total width reserved right-to-left for whichever of close/minimize/presetBrowser are present, so the decorative bars don't draw behind them.
