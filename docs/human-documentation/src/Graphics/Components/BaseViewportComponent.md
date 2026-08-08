# BaseViewportComponent

## Related docs
- Hierarchy root: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) — this class stands *outside* that hierarchy but honors the same `isResizable()` contract. Analogous sibling: [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) (same diamond, against `juce::Slider`).
- Descendant: [`docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md) — the only member so far.
- [`docs/conventions.md`](docs/conventions.md) → "Component family / base-class structure".
- [`docs/glossary.md`](docs/glossary.md) → "Component family".
- [`docs/lessons.md`](docs/lessons.md) → 2026-07-05 entry — the diamond constraint, confirmed to apply identically to `juce::Viewport`.

## Role
The sibling base for components that need real `juce::Viewport` API (scrolling, a scrolled child) rather than plain `juce::Component`. Its only shared surface is the `isResizable()` contract — it holds no behavior beyond that.

## Design reasoning

**It's a standalone sibling purely because of the inheritance constraint — not because it's a behavioral family.** Unlike the interactive bases (which share real hover/press/color logic), `BaseViewportComponent` exists only so a `Viewport`-rooted widget can still answer the same `isResizable()` query every other `Components/` widget answers, letting callers treat the whole folder uniformly. C++ can't cleanly multiple-inherit both a `Component`-rooted base and `juce::Viewport` (JUCE doesn't declare `Component` as a virtual base in `Viewport`, `juce_Viewport.h:53`), the *same* diamond that made [`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) a standalone sibling. So it stands outside the [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) hierarchy and re-declares `isResizable()` (pure virtual) locally.

**A family of one still gets its own base and its own folder.** [`ViewportHorizontalComponent`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md) is currently the only descendant; the base and the `Components/Viewport/` folder exist anyway, matching how every other family is structured, so a future `ViewportVertical` (or any second viewport) drops in without a reorganization.

## History & evolution

**Not originally scoped — added mid-Chapter 3 of the 2026-07-05 consolidation plan (`efa8156` → `3aabe4f`).** The plan's original text assumed `ViewportHorizontalComponent` would be a plain `BaseComponent` descendant. When `ViewportHorizontalComponent : public BaseComponent` hit the *identical* diamond via `juce::Viewport` (confirmed against `juce_Viewport.h:53`), this base was added — decided with the developer rather than guessed. The visible fallout is a two-step move: `ViewportHorizontalComponent` first landed in `General/`, then moved to `Viewport/` once its own base existed. This is the concrete case that generalized the diamond lesson from "just `juce::Slider`" to "any second `Component`-rooted JUCE branch."

**Why horizontal-only in the first place (2026-07-23 grill).** The viewport "was initially needed in only one direction, so that is how it was built." Both-directions-at-once is expected to be rare ("maybe only an effects patcher"); a vertical or 2D viewport is not a near-term need. Directionality is treated as a *functional axis to split on* — a future `ViewportVertical` would be a separate component, not a configurable 2-axis one — the same single-functionality granularity principle behind `Button`→`ButtonText`/`ButtonIcon` and `BoxSlider`→horizontal/vertical (see `_module.md`).

## Open questions / friction with Plugin-vision
- **A 2D/both-axis viewport for the effects-patcher canvas** (`plugin-vision.md` §6.3) may eventually be needed. Per the granularity principle the current lean is still *separate* components per direction rather than one 2-axis viewport, but a free-pan/zoom canvas may not fit the split-by-axis model at all — decide when the patcher is built.

## Reference

Every member of `BaseViewportComponent`, one line each:

- `BaseViewportComponent() = default` / `~BaseViewportComponent() override` — trivial ctor; empty dtor. **Deliberately kept while the 17 leaf classes lost theirs (2026-08-08):** an out-of-line destructor definition anchors the vtable to one translation unit instead of emitting it in every one, which is a property only a polymorphic base has. See `docs/conventions.md` → "Empty destructors".
- `virtual bool isResizable() const = 0` — the sole shared surface; same contract as `BaseComponent::isResizable()`, duplicated here (not shared) because of the inheritance constraint; the concrete viewport derives it from its config.
- *(private)* `JUCE_DECLARE_NON_COPYABLE(BaseViewportComponent)`.

## Source files

**Documents this file:**
- [`src/Graphics/Components/BaseViewportComponent.h`](src/Graphics/Components/BaseViewportComponent.h)
- [`src/Graphics/Components/BaseViewportComponent.cpp`](src/Graphics/Components/BaseViewportComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.cpp`](src/Graphics/Components/BaseInteractiveSliderComponent.cpp)
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.h`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.h)
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp)
