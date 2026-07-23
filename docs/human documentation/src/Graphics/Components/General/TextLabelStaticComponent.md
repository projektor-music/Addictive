# TextLabelStaticComponent

## Related docs
- **Source**: [`src/Graphics/Components/General/TextLabelStaticComponent.h`](../../../../../../src/Graphics/Components/General/TextLabelStaticComponent.h) / [`.cpp`](../../../../../../src/Graphics/Components/General/TextLabelStaticComponent.cpp).
- [`_module.md`](../_module.md) — this component is referenced there as the counter-example to the button family's hover-state/live-repaint gap.
- [`../../Configs/Components/TextLabelStaticConfig.md`](../../Configs/Components/TextLabelStaticConfig.md) — the config this component styles from.
- [`docs/conventions.md`](../../../../../conventions.md) → "Bool convention" and "Content vs. style — keep config count low" — `isItalic()`/`text` follow the established patterns.

## Role
A non-interactive text label — a field descriptor or similar static caption — styled by `TextLabelStaticConfig` with its string content supplied at construction and updatable via `setText()`.

## Design reasoning

**Resolves its `StateColorConfig` fresh inside `paint()`, unlike the button family — and this is generational, not a deliberate rule.** `paint()` calls `ConfigFactory::getInstance().getStateColorConfig(config.getTextKey())` directly every time it draws, rather than caching a resolved colour in a member field. This means it would correctly pick up a future live `config...= ...` + `repaint` command, unlike `ButtonTextComponent`/`ButtonIconComponent`/`MenuDropdownComponent`/`MenuItemComponent` (see `_module.md`). This wasn't a considered fix for that gap: `TextLabelStaticComponent` was written later in the project's history, once the config system had matured further, and — having no hover/select state to track at all, since it's non-interactive — there was simply nothing to cache. The "correct" behavior here is an accident of having no state transitions to store, not evidence of an intentional interactive-vs-static resolving rule.

## Reference

Every member of `TextLabelStaticComponent`, one line each:

- `TextLabelStaticComponent(ConfigKeys::TextLabelStaticType key, juce::String text)` — resolves `TextLabelStaticConfig`; `text` is per-instance content.
- `~TextLabelStaticComponent() override` — empty; default member teardown.
- `void setText(const juce::String& newText)` — updates the string and calls `repaint()`.
- `void paint(juce::Graphics&) override` — resolves `textKey` fresh every call (no caching, see Design reasoning), sets font/italics/justification from config, draws `text`.
- `void resized() override` — empty; sizing is entirely externally driven via `setBounds()` from the parent.
- `const TextLabelStaticConfig& config` *(private)* — resolved style data.
- `juce::String text` *(private)* — the displayed string, per-instance content, mutable via `setText()`.
