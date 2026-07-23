# ViewportHorizontalComponent

## Related docs
- **Source**: [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.h`](../../../../../../src/Graphics/Components/Viewport/ViewportHorizontalComponent.h) / [`.cpp`](../../../../../../src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp).
- [`_module.md`](../_module.md) — the framing note on accumulating input/behavior hardcodes (this file's remap + scroll amount) until a unified accessibility/input pass, rather than fixing them one at a time.
- [`../../Configs/Components/ViewportHorizontalConfig.md`](../../Configs/Components/ViewportHorizontalConfig.md) — the config this component styles from (currently only the shared per-axis fixed-size fields).
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](../../../../../overviews/2026-07-04_future-architecture-snapshot.md) — notes this component already remaps vertical scroll to horizontal, making it a strong existing-component fit for future horizontally-scrolling panels.

## Role
A `juce::Viewport` that remaps plain vertical mouse-wheel input to horizontal scrolling, for horizontally-laid-out content strips.

## Design reasoning

**Vertical wheel input is deliberately remapped to horizontal scroll.** `mouseWheelMove()` takes `wheel.deltaY` (what an ordinary mouse wheel produces) and applies it to the horizontal view position instead of the default vertical one. This was done specifically to make horizontal scrolling work with a plain mouse wheel — without the remap, scrolling this viewport would need Shift held (the OS/JUCE default for wheel-to-horizontal), which is worse UX for content meant to read as a natural horizontal strip.

**This is one instance of a broader, deliberately-deferred pattern.** The remap (and its hardcoded `scrollAmount = 150.0f`) is one of several small hardcoded input/behavior decisions across `Components/` made for a single input device (a plain wheel mouse) ahead of the project's accessibility/input-device work being designed. The plan is to consolidate these into one consistent set of behavioral rules once more is known about accessibility and usability needs, and apply that as a single refactor across every affected element — not to fix this one file's scroll amount or remap logic in isolation. See `_module.md` for the other items in this same category.

## Reference

Every member of `ViewportHorizontalComponent`, one line each:

- `explicit ViewportHorizontalComponent(ConfigKeys::ViewportHorizontalType key)` — resolves `ViewportHorizontalConfig`, which currently carries only the shared per-axis fixed-size fields (no colour styling of its own; a viewport has no visible chrome beyond its scrolled content).
- `~ViewportHorizontalComponent() override` — empty; default member teardown.
- `bool isResizable() const override` — duplicated derivation (`!config.getFixedWidth().has_value() && !config.getFixedHeight().has_value()`), not forwarded: this class stands outside the `BaseComponent` hierarchy (derives `BaseViewportComponent : public juce::Viewport`), so it can't share `BaseComponent`'s own derived `isResizable()`.
- `void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override` — remaps `wheel.deltaY` to horizontal `setViewPosition()`, scaled by a local hardcoded `scrollAmount` (150.0f); no-op if nothing is set as the viewed component.
- `const ViewportHorizontalConfig& config` *(private)* — resolved style/behaviour data.
