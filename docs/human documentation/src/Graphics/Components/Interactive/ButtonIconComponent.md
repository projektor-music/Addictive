# ButtonIconComponent

## Related docs
- **Source**: [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](../../../../../../src/Graphics/Components/Interactive/ButtonIconComponent.h) / [`.cpp`](../../../../../../src/Graphics/Components/Interactive/ButtonIconComponent.cpp).
- [`ButtonTextComponent.md`](ButtonTextComponent.md) — the sibling this mirrors field-for-field (`ButtonIconConfig` mirrors `ButtonTextConfig`); see that doc and `_module.md` for why the two stay separate files rather than sharing a base class.
- [`_module.md`](../_module.md) — shared open questions that apply here too: the hover-state/live-repaint gap (resolved 2026-07-04), and the hardcoded font-height gap.
- [`HeaderComponent.md`](../General/HeaderComponent.md) — the header's close/minimize buttons are planned to migrate from `ButtonTextComponent` to this component.
- [`../../Configs/Components/ButtonIconConfig.md`](../../Configs/Components/ButtonIconConfig.md) — the config this component styles from.
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](../../../../../overviews/2026-07-04_future-architecture-snapshot.md) §2 "IconManager" — the planned fix for this component's icon glyph currently being a hardcoded literal at each construction site.

## Role
A clickable icon button with hover/pressed color states, styled by `ButtonIconConfig` and given its icon glyph as per-instance content — the icon counterpart to `ButtonTextComponent`.

## Design reasoning

**Deliberately duplicated with `ButtonTextComponent` rather than sharing a base class.** Same "what you see is what you edit" reasoning as its sibling — see `_module.md`.

**Icon is `juce::String`, not `std::string`, because it must hold a wide codepoint.** The icon is a single glyph from the `FontManager::Icon` (Phosphor) typeface's private-use-area codepoints (e.g. `juce::String::charToString((juce::juce_wchar) 0xE138)`) — not narrow text, so it needs `juce::String`'s wide-character support, unlike `ButtonTextComponent::label`, which is ordinary ASCII text and stays `std::string`.

**The icon glyph is a hardcoded literal per call site today — an identified, not-yet-executed redesign target.** Every construction site passes its own raw codepoint literal directly. See the `IconManager` proposal in `docs/overviews/2026-07-04_future-architecture-snapshot.md` for the planned fix: resolving icons by a named key through a manager (which internally calls `FontManager`) instead, the same scattered-values-to-single-manager pattern already applied to colors (`ColorManager`) and fonts (`FontManager`) themselves.

## Open questions / friction with Plugin-vision

- ~~**Shared the hover-state/live-repaint gap described in `_module.md`.**~~ **Resolved 2026-07-04**:
  `paint()` now calls a private `resolveColor()` helper fresh every call instead of reading cached
  `current*` members — see the module doc.
- **Shares the hardcoded-font-height gap described in `_module.md`.** `paint()` hardcodes `.withHeight(14.0f)` instead of reading it from `ButtonIconConfig`.
- **Icon-glyph hardcoding should route through the future `IconManager` once it exists**, rather than staying a raw literal at each call site — see Design reasoning above.

## Reference

Every member of `ButtonIconComponent`, one line each:

- `ButtonIconComponent(ConfigKeys::ButtonIconType key, const juce::String& icon)` — resolves `ButtonIconConfig`; `icon` is per-instance content, not config data; sets pointing-hand cursor and click interception.
- `~ButtonIconComponent() override` — empty; default member teardown.
- `std::function<void()> onClick` — fired on mouse-up.
- `void mouseDown(const juce::MouseEvent& event) override` — sets `pressed = true`, repaints.
- `void mouseUp(const juce::MouseEvent& event) override` — clears `pressed`, fires `onClick`, repaints.
- `void mouseEnter(const juce::MouseEvent& event) override` — sets `hovering = true`, repaints.
- `void mouseExit(const juce::MouseEvent& event) override` — sets `hovering = false`, repaints.
- `void paint(juce::Graphics&) override` — draws background/outline/icon via `resolveColor()` (fresh every call, no caching) with `.withHeight(14.0f)` hardcoded.
- `void resized() override` — empty; sizing is entirely externally driven via `setBounds()` from the parent.
- `const ButtonIconConfig& config` *(private)* — resolved style data.
- `juce::String icon` *(private)* — the glyph, per-instance content.
- `bool hovering`, `pressed` *(private)* — interaction-state flags; `currentState()` derives the active `State` (`Base`/`Hover`/`Select`) from them.
- `[[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const` *(private)* — resolves a role's colour for `currentState()`, called fresh from `paint()` every call.
