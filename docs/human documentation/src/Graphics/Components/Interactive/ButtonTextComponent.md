# ButtonTextComponent

## Related docs
- **Source**: [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](../../../../../../src/Graphics/Components/Interactive/ButtonTextComponent.h) / [`.cpp`](../../../../../../src/Graphics/Components/Interactive/ButtonTextComponent.cpp).
- [`_module.md`](../_module.md) — two shared points that apply directly to this file: (1) why near-identical widgets like this one and `ButtonIconComponent` are kept as separate files rather than sharing a base class; (2) the hover-stateful-widgets/live-command-repaint gap this component used to have, resolved 2026-07-04.
- [`HeaderComponent.md`](../General/HeaderComponent.md) — the primary consumer today (close/minimize buttons); notes the plan to migrate those two specific uses to `ButtonIconComponent`.
- [`ButtonIconComponent.md`](ButtonIconComponent.md) — the sibling this mirrors field-for-field.
- [`../../Configs/Components/ButtonTextConfig.md`](../../Configs/Components/ButtonTextConfig.md) — the config this component styles from.
- [`docs/conventions.md`](../../../../../conventions.md) → "Content vs. style — keep config count low" — why `label` is a constructor argument rather than living on `ButtonTextConfig`.

## Role
A clickable text-label button with hover/pressed color states, styled by `ButtonTextConfig` and given its label as per-instance content.

## Design reasoning

**Deliberately duplicated with `ButtonIconComponent` rather than sharing a base class.** The two components have nearly identical mouse-handling and `paint()` structure (see `_module.md`'s "what you see is what you edit" principle) — this is accepted, not overlooked, duplication.

**Label is `std::string`, not `juce::String`.** A text-label button's content is ordinary narrow text, so `std::string` is sufficient — unlike `ButtonIconComponent`'s `juce::String`, which specifically needs to hold single Private-Use-Area codepoints from `FontManager`'s icon typeface that don't fit `std::string`/`char`.

## Open questions / friction with Plugin-vision

- ~~**Shared the hover-state/live-repaint gap described in `_module.md`.**~~ **Resolved 2026-07-04**:
  `paint()` now calls a private `resolveColor()` helper fresh every call instead of reading cached
  `current*` members — see the module doc.
- **Shares the hardcoded-font-height gap described in `_module.md`.** `paint()` hardcodes `.withHeight(14.0f)` instead of reading it from `ButtonTextConfig` — confirmed as a gap, not intentional; font height should become a config field like `outlineWidth`/`outlineRounding`.

## Reference

Every member of `ButtonTextComponent`, one line each:

- `ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label)` — resolves `ButtonTextConfig`; `label` is per-instance content, not config data; sets pointing-hand cursor and click interception.
- `~ButtonTextComponent() override` — empty; default member teardown.
- `std::function<void()> onClick` — fired on mouse-up.
- `void mouseDown(const juce::MouseEvent& event) override` — sets `pressed = true`, repaints.
- `void mouseUp(const juce::MouseEvent& event) override` — clears `pressed`, fires `onClick`, repaints.
- `void mouseEnter(const juce::MouseEvent& event) override` — sets `hovering = true`, repaints.
- `void mouseExit(const juce::MouseEvent& event) override` — sets `hovering = false`, repaints.
- `void paint(juce::Graphics&) override` — draws background/outline/label via `resolveColor()` (fresh every call, no caching) with `.withHeight(14.0f)` hardcoded.
- `void resized() override` — empty; sizing is entirely externally driven via `setBounds()` from the parent; the button has no internal layout of its own.
- `const ButtonTextConfig& config` *(private)* — resolved style data.
- `std::string label` *(private)* — the button text, per-instance content.
- `bool hovering`, `pressed` *(private)* — interaction-state flags; `currentState()` derives the active `State` (`Base`/`Hover`/`Select`) from them.
- `[[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const` *(private)* — resolves a role's colour for `currentState()`, called fresh from `paint()` every call.
