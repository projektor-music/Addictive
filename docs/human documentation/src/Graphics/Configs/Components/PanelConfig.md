# PanelConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Components/PanelConfig.h`](../../../../../../src/Graphics/Configs/Components/PanelConfig.h).
- [`../../Components/General/PanelComponent.md`](../../Components/General/PanelComponent.md) — the component this styles; covers the outline-via-transparency mechanism (why `PanelConfig` has no `hasOutline` field) in full, not repeated here.
- [`../_module.md`](../_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`../../_module.md`](../../_module.md) — the removed `PanelComponent`→`HeaderComponent` outline-sharing dependency this file's unused fields are a leftover of.

## Role
Visual style data for `PanelComponent`: an optional header key, and the panel's colour palette.

## Design reasoning

**`outlineAccentKey`, `selectedKey`, and `backgroundHoverKey` are unused leftovers of a removed design, not forward groundwork.** Nothing in the codebase calls `getOutlineAccentKey()`, `getSelectedKey()`, or `getBackgroundHoverKey()` — `PanelComponent::paint()` only ever reads `getBackgroundKey()` and `getOutlineMainKey()`. More specifically than "shared with the header" (the doc comment's own framing): these date from an earlier design where a component's hosted children took visual properties **directly from the parent's config** instead of resolving their own — the same general anti-pattern as the reverted "parent resolves child's config" approach documented in `src/Graphics/Components/_module.md`, applied here at the colour-palette level rather than the whole-config level. `HeaderComponent`'s removed outline-signaling dependency (`src/Graphics/_module.md`) was one concrete instance of it. Once components were required to resolve their own style independently, these three fields lost their consumer but were never cleaned up alongside that change. **Confirmed as dead, not planned groundwork; already flagged by the developer for proper removal** (removing them touches the constructor signature and all six `PanelType` `ConfigFactory::emplace()` call sites — treat as a deliberate future cleanup pass, not an incidental edit).

## Reference

Every member of `PanelConfig`, one line each:

- `PanelConfig(headerKey, backgroundKey, outlineMainKey, outlineAccentKey, selectedKey, backgroundHoverKey, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object.
- `hasHeader() const` — returns whether `headerKey` has a value.
- `getHeaderKey() const` — dereferences `headerKey`; caller must guard with `hasHeader()` first.
- `getBackgroundKey() const` — returns `backgroundKey`; consumed by `PanelComponent::paint()` today.
- `getOutlineMainKey() const` — returns `outlineMainKey`; consumed by `PanelComponent::paint()` today.
- `getOutlineAccentKey() const` — returns `outlineAccentKey`; unused, see Design reasoning.
- `getSelectedKey() const` — returns `selectedKey`; unused, see Design reasoning.
- `getBackgroundHoverKey() const` — returns `backgroundHoverKey`; unused, see Design reasoning.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes); consumed by `PanelComponent::getFixedWidth()` (see `conventions.md`'s "Per-axis fixed size"). `TuningPanel`'s own entry is the one real fixed-width/flex-height panel today.
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `headerKey` *(private)* — `std::optional<ConfigKeys::HeaderType>`; presence means "build a header," absence means headerless.
- `backgroundKey`, `outlineMainKey` *(private)* — the two colour keys actually consumed by `PanelComponent::paint()` today.
- `outlineAccentKey`, `selectedKey`, `backgroundHoverKey` *(private)* — unused, see Design reasoning.
- `fixedWidth`, `fixedHeight` *(private)* — the shared per-axis fixed-size fields (resizes plan §4.2).
