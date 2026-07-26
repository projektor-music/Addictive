# ViewportHorizontalComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md) — the (currently single-member) family base this derives from (`: public juce::Viewport`, outside the `BaseComponent` hierarchy), whose only shared surface is the `isResizable()` contract this class implements.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the framing note on accumulating input/behavior hardcodes (this file's remap + scroll amount) until a unified accessibility/input pass, rather than fixing them one at a time.
- [`docs/human-documentation/src/Graphics/Configs/Components/ViewportHorizontalConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ViewportHorizontalConfig.md) — the config this component styles from (currently only the shared per-axis fixed-size fields).
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](docs/overviews/2026-07-04_future-architecture-snapshot.md) — notes this component already remaps vertical scroll to horizontal, making it a strong existing-component fit for future horizontally-scrolling panels.

## Role
A `juce::Viewport` that remaps plain vertical mouse-wheel input to horizontal scrolling, for horizontally-laid-out content strips.

## Design reasoning

**Vertical wheel input is deliberately remapped to horizontal scroll.** `mouseWheelMove()` takes `wheel.deltaY` (what an ordinary mouse wheel produces) and applies it to the horizontal view position instead of the default vertical one. This was done specifically to make horizontal scrolling work with a plain mouse wheel — without the remap, scrolling this viewport would need Shift held (the OS/JUCE default for wheel-to-horizontal), which is worse UX for content meant to read as a natural horizontal strip.

**This is one instance of a broader, deliberately-deferred pattern.** The remap is one of several small hardcoded input/behavior decisions across `Components/` made for a single input device (a plain wheel mouse) ahead of the project's accessibility/input-device work being designed. (`scrollAmount` itself moved onto [`ViewportHorizontalConfig`](docs/human-documentation/src/Graphics/Configs/Components/ViewportHorizontalConfig.md) on 2026-07-26 — that settled only *where the value lives*, not what wheel behaviour should be, so the deferral below is unaffected.) The plan is to consolidate these into one consistent set of behavioral rules once more is known about accessibility and usability needs, and apply that as a single refactor across every affected element — not to fix this one file's scroll amount or remap logic in isolation. See `_module.md` for the other items in this same category.

## History & evolution

**One of the oldest files in the project** — stamped `Created: 8 Nov 2025`, it's an old-repo survivor (`HorizontalViewport`), one of the few `Graphics/` classes that ever had a real consumer there. **Horizontal-only from the start, by the single-functionality granularity principle (2026-07-23 grill):** "it was initially needed in only one direction, so that is how it was built." Directionality is treated as a functional axis to split on — a future `ViewportVertical` would be a *separate* component, not a configurable 2-axis one — the same call behind `Button`→`ButtonText`/`ButtonIcon` and `BoxSlider`→horizontal/vertical. A both-axis viewport is expected to be rare ("maybe only an effects patcher").

**Forced `BaseViewportComponent` into existence mid-Chapter 3 of the 2026-07-05 consolidation.** The plan assumed this class would be a plain [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) descendant, but `: public BaseComponent` hit the *identical* diamond as the sliders (via `juce::Viewport`, `juce_Viewport.h:53`). So `BaseViewportComponent` was added and this class moved from `General/` to `Viewport/` — the two-step move visible in `efa8156` → `3aabe4f`. It's the case that generalized the diamond lesson from "just `juce::Slider`" to any second `Component`-rooted JUCE branch. See [`docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md).

## Reference

Every member of `ViewportHorizontalComponent`, one line each:

- `explicit ViewportHorizontalComponent(ConfigKeys::ViewportHorizontalType key)` — resolves [`ViewportHorizontalConfig`](docs/human-documentation/src/Graphics/Configs/Components/ViewportHorizontalConfig.md), which currently carries only the shared per-axis fixed-size fields (no colour styling of its own; a viewport has no visible chrome beyond its scrolled content).
- `~ViewportHorizontalComponent() override` — empty; default member teardown.
- `bool isResizable() const override` — duplicated derivation (`!config.getFixedWidth().has_value() && !config.getFixedHeight().has_value()`), not forwarded: this class stands outside the `BaseComponent` hierarchy (derives `BaseViewportComponent : public juce::Viewport`), so it can't share `BaseComponent`'s own derived `isResizable()`.
- `void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override` — remaps `wheel.deltaY` to horizontal `setViewPosition()`, scaled by `config.getScrollAmount()` (`150.0f`); no-op if nothing is set as the viewed component.
- `const ViewportHorizontalConfig& config` *(private)* — resolved style/behaviour data.

## Source files

**Documents this file:**
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.h`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.h)
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/BaseViewportComponent.h`](src/Graphics/Components/BaseViewportComponent.h)
- [`src/Graphics/Components/BaseViewportComponent.cpp`](src/Graphics/Components/BaseViewportComponent.cpp)
- [`src/Graphics/Configs/Components/ViewportHorizontalConfig.h`](src/Graphics/Configs/Components/ViewportHorizontalConfig.h)
