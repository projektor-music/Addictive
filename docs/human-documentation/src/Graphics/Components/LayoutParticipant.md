# LayoutParticipant

## Related docs
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the `Components/` folder reasoning.
- [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) — the `juce::Component` family root, and the owner of `layoutRow()`, the only consumer of this contract.
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) and [`docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md) — the two families that stand outside `BaseComponent`'s hierarchy, and the reason this class exists.
- [`docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) — the box model's authored numbers.
- [`docs/conventions.md`](docs/conventions.md) → "Component and config architecture" — the box model's mechanical rules, marked as not to be re-opened.
- [`docs/lessons.md`](docs/lessons.md) → 2026-07-05 entry — the C++ diamond constraint that forced three sibling bases rather than one.

## Role
The layout contract shared by every widget the box model applies to, and the implementation of that model's maths. It holds the four per-axis/per-band getters, the derived `isResizable()`, the CSS-order inset helpers (`getBorderBounds()`/`getContentBounds()`), the margin-extent accessors and `resolveTextHeight()` — without deriving `juce::Component` at all. Implementers supply `asComponent()`; everything else has a working default.

## Design reasoning

**It exists because C++ and JUCE together make one shared base impossible.** `juce::Slider` and `juce::Viewport` declare `juce::Component` as a plain base rather than a virtual one (verified against the pinned submodule, 2026-07-05), so a class deriving either of them cannot also derive a `Component`-rooted `BaseComponent` — it would carry two ambiguous `Component` subobjects. `LayoutParticipant` sidesteps that by not deriving `juce::Component`: it reaches the two `Component` methods the box maths actually needs (`getLocalBounds()`, `isTransformed()`) through a virtual `asComponent()` hop instead. No diamond exists anywhere, and no virtual inheritance is used.

**An abstract base with shared implementation, not a pure interface.** The contract is only four getters, but the codebase builds *six* concrete helpers on them, all of which read `getLocalBounds()`/`isTransformed()` and consult `GlobalScaleManager`. A pure interface carrying only the getters would have left that box maths to be reimplemented per family — three copies of the CSS band order and three places for the double-scaling rule to drift apart. That is precisely the duplication the extraction exists to remove, so a shape that reintroduces it one level down defeats the purpose. `LayoutParticipant` therefore implements the six helpers itself, in terms of its own pure virtuals.

**Rejected alternatives** (2026-08-19):
- **Free functions over a pure interface** (`LayoutBox::contentBounds(*this)`) — also one implementation, and a cleaner contract/behaviour split. Rejected because every existing call site changes syntax, spreading the diff across every component instead of confining it to three base classes.
- **CRTP mixin** — avoids the virtual `asComponent()` hop and keeps member-call syntax. Rejected because it turns the three base classes into templates, while `layoutRow()` still needs a non-template common type to hold children in a `std::vector`: two mechanisms where one suffices.
- **Re-declaring the contract on each family**, which is what the known-issues burndown originally proposed. Rejected because it creates a third copy with no compiler link between the copies, and leaves `layoutRow()` still unable to accept a slider — so the added API stays unreachable, which is exactly how the dead `isResizable()` came about in the first place.

**This is not a re-opening of the box model.** `docs/conventions.md` marks the `EdgeConfig` box model as settled and not to be re-opened. Not one of its rules changed here: the band order, the scaling rule, the non-negative clamping and the throw-on-unpopulated-key behaviour all moved verbatim out of `BaseComponent`. What changed is *which classes can participate* — extending reach, not redesigning.

**The two `asComponent()` overloads exist for constness, not for choice.** Every implementer returns `*this` from both. All six helpers are `const`, so a `const` path needs a `const juce::Component&`; without the second overload the maths could not be called on a `const` widget.

**The private `resolveEdges()`/`removeEdges()` pair moved too, and had to.** They are not part of the contract — they are the single place both the trimming helpers and the margin-extent accessors get their numbers from. Leaving them on `BaseComponent` would have split one calculation across two classes, so they travelled with the six public helpers they serve.

## History & evolution

**Extracted 2026-08-20**, from `BaseComponent`, as Chapter 1 of the layout-participant plan.

**What it was carved out of.** Before the extraction, `BaseComponent` owned the entire box model, and the slider and viewport families stood outside it by the JUCE constraint above. Those two families each re-declared a *pure virtual* `isResizable()` "for symmetry", with header comments instructing that the duplicated expression be kept identical to `BaseComponent`'s by hand.

**The finding that reshaped the work.** An audit for the 2026-08-19 grill checked that premise against the code and it did not hold. The re-declared `isResizable()` was **dead API**: implemented by exactly three concrete classes (`BoxSliderVerticalComponent`, `BoxSliderHorizontalComponent`, `ViewportHorizontalComponent`) and called by *nothing* — the only callers anywhere were unit tests exercising `BaseComponent`'s own version. Its documentation justified it as "letting callers treat the whole folder uniformly"; those callers did not exist.

**Why re-declaring more of the contract would have made that worse.** The box model's only consumer is `layoutRow()`, which took `std::vector<BaseComponent*>` — so sliders and viewports could not be row members at all. Adding `getMarginKey()` to them would have given them margin support that the margin-consuming mechanism still could not reach: dead API a second time, produced by the same reasoning that produced the first. That is what turned the task from a contract-duplication question into a **capability** one, and the answer to "one pass or two?" into **one**, because a single base carries both contracts.

## Open questions / friction with Plugin-vision

- **`applyFixedSizeFromConfig()` deliberately stayed on `BaseComponent`.** It calls `setSize()`, which is an action on a widget's own bounds rather than a query, and this class is query-only by design. Its three callers are all `BaseComponent` descendants. If a slider or viewport ever needs the same convenience, the question of whether a query-only base should gain an action is worth answering explicitly rather than by drift.

## Reference

- `virtual juce::Component& asComponent()` / `virtual const juce::Component& asComponent() const` — pure virtual; the only thing an implementer *must* provide. Every implementation is `return *this;`.
- `virtual std::optional<int> getFixedWidth() const` / `getFixedHeight() const` — default `std::nullopt` (the axis flexes). `std::optional<int>` end-to-end so "fixed, but no size given" is unrepresentable.
- `bool isResizable() const` — **non-virtual and derived**: `!getFixedWidth().has_value() && !getFixedHeight().has_value()`. No subclass can answer it inconsistently with the two getters.
- `virtual std::optional<ConfigKeys::EdgeType> getMarginKey() const` / `getPaddingKey() const` — default `std::nullopt`. This class resolves the key but never holds a config itself.
- `juce::Rectangle<int> getBorderBounds() const` — local bounds minus the margin. Resolved against current bounds every call, never cached; clamped non-negative; throws on a set-but-unpopulated key.
- `juce::Rectangle<int> getContentBounds() const` — `getBorderBounds()` minus the padding. Full band order is bounds → minus margin → border → minus padding → content, matching CSS.
- `int getTotalMarginWidth() const` / `getTotalMarginHeight() const` — left+right and top+bottom, scaled exactly as `getBorderBounds()` scales them; zero with no margin key. For a parent sizing a slot: the margin lives *inside* the widget's own bounds, so add these to the intended render size.
- `float resolveTextHeight(int maxTextHeight) const` — caps the config's authored `textHeight` to the content box's **height only**, never the measured string width.
- `juce::BorderSize<int> resolveEdges(key) const` *(private)* — resolves one optional key to its [`EdgeConfig`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) and scales the four edges by the step. Scales only when `asComponent().isTransformed()` is false, because a transform already cascades to everything painted inside the widget and scaling again would square the step.
- `juce::Rectangle<int> removeEdges(bounds, key) const` *(private)* — trims `resolveEdges(key)` off `bounds`, clamping to a non-negative size. Deliberately not `BorderSize::subtractedFrom()`, which does not clamp.

## Source files

**Documents this file:**
- [`src/Graphics/Components/LayoutParticipant.h`](src/Graphics/Components/LayoutParticipant.h)
- [`src/Graphics/Components/LayoutParticipant.cpp`](src/Graphics/Components/LayoutParticipant.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/BaseViewportComponent.h`](src/Graphics/Components/BaseViewportComponent.h)
- [`src/Graphics/Configs/Shared/EdgeConfig.h`](src/Graphics/Configs/Shared/EdgeConfig.h)
