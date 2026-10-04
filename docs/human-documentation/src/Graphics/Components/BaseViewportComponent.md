# BaseViewportComponent

## Related docs
- Hierarchy root: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) — this class stands *outside* that hierarchy, but since 2026-08-20 shares its layout contract by inheriting [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) rather than re-declaring it. Analogous sibling: [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) (same diamond, against `juce::Slider`).
- Descendant: [`docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md) — the only member so far.
- [`docs/conventions.md`](docs/conventions.md) → "Component family / base-class structure".
- [`docs/glossary.md`](docs/glossary.md) → "Component family".
- [`docs/lessons.md`](docs/lessons.md) → 2026-07-05 entry — the diamond constraint, confirmed to apply identically to `juce::Viewport`.

## Role
The sibling base for components that need real `juce::Viewport` API (scrolling, a scrolled child) rather than plain `juce::Component`. It holds no behaviour of its own: its entire shared surface is [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md)'s layout contract, plus the `asComponent()` implementation and one disambiguating `using` that let it inherit that contract at all.

## Design reasoning

**It's a standalone sibling purely because of the inheritance constraint — not because it's a behavioral family.** Unlike the interactive bases (which share real hover/press/color logic), `BaseViewportComponent` exists only so a `Viewport`-rooted widget can still answer the same `isResizable()` query every other `Components/` widget answers, letting callers treat the whole folder uniformly. C++ can't cleanly multiple-inherit both a `Component`-rooted base and `juce::Viewport` (JUCE doesn't declare `Component` as a virtual base in `Viewport`, `juce_Viewport.h:53`), the *same* diamond that made [`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) a standalone sibling. So it stands outside the [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) hierarchy — but as of 2026-08-20 it no longer *re-declares* anything: it inherits [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md), which carries the contract without deriving `juce::Component` and therefore fits under `juce::Viewport` as happily as under `BaseComponent`.

**A family of one still gets its own base and its own folder.** [`ViewportHorizontalComponent`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md) is currently the only descendant; the base and the `Components/Viewport/` folder exist anyway, matching how every other family is structured, so a future `ViewportVertical` (or any second viewport) drops in without a reorganization.

## History & evolution

**Joined the shared layout contract, 2026-08-20.** Until then this class re-declared a pure virtual `isResizable()` "for symmetry" with `BaseComponent`, and its one concrete subclass answered it by hand-copying the same expression. An audit for the 2026-08-19 grill found that **nothing ever called it** — the only callers anywhere were unit tests exercising `BaseComponent`'s own version — so the symmetry was with a contract that had no consumer. The repair was to give the contract a consumer rather than another copy: [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) now carries it, this class inherits it, and `BaseComponent::layoutRow()` is being widened to accept any participant.

**The `getContentBounds()` collision was found during that work and is worth remembering.** It is invisible until the two bases are actually combined, and it fails at compile time rather than silently, so it cannot cause a wrong result — but it is the kind of thing that makes an otherwise mechanical change stop building for a non-obvious reason.

**Not originally scoped — added mid-Chapter 3 of the 2026-07-05 consolidation plan (`efa8156` → `3aabe4f`).** The plan's original text assumed `ViewportHorizontalComponent` would be a plain `BaseComponent` descendant. When `ViewportHorizontalComponent : public BaseComponent` hit the *identical* diamond via `juce::Viewport` (confirmed against `juce_Viewport.h:53`), this base was added — decided with the developer rather than guessed. The visible fallout is a two-step move: `ViewportHorizontalComponent` first landed in `General/`, then moved to `Viewport/` once its own base existed. This is the concrete case that generalized the diamond lesson from "just `juce::Slider`" to "any second `Component`-rooted JUCE branch."

**Why horizontal-only in the first place (2026-07-23 grill).** The viewport "was initially needed in only one direction, so that is how it was built." Both-directions-at-once is expected to be rare ("maybe only an effects patcher"); a vertical or 2D viewport is not a near-term need. Directionality is treated as a *functional axis to split on* — a future `ViewportVertical` would be a separate component, not a configurable 2-axis one — the same single-functionality granularity principle behind `Button`→`ButtonText`/`ButtonIcon` and `BoxSlider`→horizontal/vertical (see `_module.md`).

## Open questions / friction with Plugin-vision
- **A 2D/both-axis viewport for the effects-patcher canvas** (`plugin-vision.md` §6.3) may eventually be needed. Per the granularity principle the current lean is still *separate* components per direction rather than one 2-axis viewport, but a free-pan/zoom canvas may not fit the split-by-axis model at all — decide when the patcher is built.

## Reference

Every member of `BaseViewportComponent`, one line each:

- `BaseViewportComponent() = default` / `~BaseViewportComponent() override` — trivial ctor; empty dtor. **Deliberately kept while the 17 leaf classes lost theirs (2026-08-08):** an out-of-line destructor definition anchors the vtable to one translation unit instead of emitting it in every one, which is a property only a polymorphic base has. See `docs/conventions.md` → "Empty destructors".
- `juce::Component& asComponent()` / `const juce::Component& asComponent() const` *(override)* — both `return *this;`; the only thing [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) requires.
- `using LayoutParticipant::getContentBounds;` — **required, not tidiness.** `juce::Viewport` declares a private `getContentBounds()` of its own (an unrelated quantity: its scrollable content area). Unqualified lookup searches both bases and ambiguity is decided *before* access is, so without this the name is a hard compile error in every subclass rather than silently resolving to `Viewport`'s. This picks the box model's.
- *(removed 2026-08-20)* `virtual bool isResizable() const = 0` — was the sole shared surface, duplicated here rather than shared because of the inheritance constraint. It turned out to be dead API: implemented by one concrete class and called by nothing. Now inherited from `LayoutParticipant`, derived and non-virtual.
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


## Declines every key (2026-10-04)

The viewport declines every key, because `juce::Viewport` would otherwise scroll on navigation keys whenever a scrollbar shows and the view would slide under the selection.
