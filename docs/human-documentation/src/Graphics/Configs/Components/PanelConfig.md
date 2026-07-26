# PanelConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) — the component this styles; covers the outline-via-transparency mechanism (why `PanelConfig` has no `hasOutline` field) in full, not repeated here.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md) — the removed `PanelComponent`→`HeaderComponent` outline-sharing dependency this file's unused fields are a leftover of.

## Role
Visual style data for [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md): an optional header key, and the panel's colour palette.

## Design reasoning

**`outlineAccentKey`, `selectedKey` and `backgroundHoverKey` are unused leftovers of a removed design, not forward groundwork.** Nothing calls `getOutlineAccentKey()`, `getSelectedKey()` or `getBackgroundHoverKey()`; `PanelComponent::paint()` reads only `getBackgroundKey()` and `getOutlineMainKey()`.

The doc comment frames them as "shared with the header," but their real origin is more specific: they date from an earlier design where a component's hosted **children took visual properties directly from the parent's config** instead of resolving their own. That is the same anti-pattern as the reverted "parent resolves child's config" approach in `src/Graphics/Components/_module.md`, applied at the colour-palette level rather than the whole-config level — and [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md)'s removed outline-signalling dependency (`src/Graphics/_module.md`) was one concrete instance of it. Once components were required to resolve their own style independently, these three fields lost their consumer and were simply never cleaned up alongside the change.

**Confirmed dead rather than planned groundwork, and already flagged by the developer for removal.** Treat it as a deliberate cleanup pass, not an incidental edit: deleting them touches the constructor signature and every `PanelType` `ConfigFactory::emplace()` call site — nine as of 2026-07-26, and growing.

## History & evolution

The shared config-system arc (reactive→proactive, the shared-style-layer rejection this config's tab panels triggered) lives in [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md); `PanelConfig` is the config the whole system was born from. This section covers its own field-shape changes.

**Deleted: the `bool outline` field and constructor parameter → outline-via-transparency (2026-07-02).** `PanelConfig` used to carry a `bool outline` and `PanelComponent` a matching `hasOutline`. `TODO.txt` asked for "null outline = no outline (remove `hasOutline`)," and of the two mechanisms an alpha-0 `ColorManager::Transparent` sentinel won over `std::optional` because **painting then never branches — alpha does the work**. So the field was deleted outright and `hasOutline()` became a computed getter (`outlineMain != Transparent`). `Transparent` was deliberately *not* added to `GraphicsImporter`'s parser, which reads 6-hex RGB only (no alpha) — an imported `"Transparent"` would silently round-trip to opaque black — so it remains a fixed, developer-only sentinel until the skin format grows an alpha channel (the likely forcing function being analyzers needing semi-transparency, not skinning per se).

**The `outlineAccentKey`/`selectedKey`/`backgroundHoverKey` trio outlived the design that used them.** They were left behind when components stopped taking colours from their parent's config — the arc is in Design reasoning above, along with the cost of removing them now.

**Per-axis `std::optional<int> fixedWidth`/`fixedHeight` replaced the whole-component `bool resizes` flag (`3bd0dec`, 2026-07-10).** The bool had been unconsumed groundwork on every config since `a0bcf0e` (2026-06-28) and lived six weeks before anything read it. It couldn't express "fixed width, flexible height" — exactly what `TuningPanel` needs (`fixedWidth = 200`, `fixedHeight = std::nullopt`) — so it became a per-axis optional pair, with `isResizable()` derived from them so the illegal state "fixed but no size" is unrepresentable. `PanelComponent` was given `getFixedWidth()`/`getFixedHeight()` overrides reading these (`8c07679`, 2026-07-09) so future fixed panels need only a config entry, no subclass.

## Reference

Every member of `PanelConfig`, one line each, grouped by role.

**Constructor**
- `PanelConfig(headerKey, backgroundKey, outlineMainKey, outlineAccentKey, selectedKey, backgroundHoverKey, outlineWidth, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object.

**Getters**
- `hasHeader() const` — returns whether `headerKey` has a value.
- `getHeaderKey() const` — dereferences `headerKey`; caller must guard with `hasHeader()` first.
- `getBackgroundKey() const` — returns `backgroundKey`; consumed by `PanelComponent::paint()` today.
- `getOutlineMainKey() const` — returns `outlineMainKey`; consumed by `PanelComponent::paint()` today.
- `getOutlineAccentKey() const` — returns `outlineAccentKey`; unused, see Design reasoning.
- `getSelectedKey() const` — returns `selectedKey`; unused, see Design reasoning.
- `getBackgroundHoverKey() const` — returns `backgroundHoverKey`; unused, see Design reasoning.
- `getOutlineWidth() const` — returns `outlineWidth`, the border stroke width; `1.0f` in every entry. Unused when `outlineMainKey` resolves to `ColorManager::Transparent`, since `paint()` skips the border entirely. Added 2026-07-26 in the four-config `outlineWidth` standardization pass (`docs/conventions.md` → "Standardized behavioral config fields"), replacing a bare literal `1` in `PanelComponent::paint()`.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes); consumed by `PanelComponent::getFixedWidth()` (see `conventions.md`'s "Per-axis fixed size"). `TuningPanel`'s own entry is the one real fixed-width/flex-height panel today.
- `getFixedHeight() const` — returns `fixedHeight`, same rule.

**Private members**
- `headerKey` — `std::optional<ConfigKeys::HeaderType>`; presence means "build a header," absence means headerless.
- `outlineWidth` — `float`; the border stroke width.
- `backgroundKey`, `outlineMainKey` — the two colour keys actually consumed by `PanelComponent::paint()` today.
- `outlineAccentKey`, `selectedKey`, `backgroundHoverKey` — unused, see Design reasoning.
- `fixedWidth`, `fixedHeight` — the shared per-axis fixed-size fields (resizes plan §4.2).

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
- [`src/Graphics/Components/General/HeaderComponent.cpp`](src/Graphics/Components/General/HeaderComponent.cpp)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
