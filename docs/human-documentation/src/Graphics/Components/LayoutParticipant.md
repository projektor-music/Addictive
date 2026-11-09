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

**Moved here from `BaseComponent` on 2026-08-20, unchanged in substance.** The reasoning below was written while this maths lived on `BaseComponent`; it describes the maths, not the class that used to hold it, so it travelled with the code rather than being rewritten.

**`getFixedWidth()`/`getFixedHeight()` are `std::optional<int>`, the same type end-to-end as the config field they forward** — so the illegal state "fixed but no size" is unrepresentable. `std::nullopt` means the axis flexes; a value freezes it at that many pixels, authored against the 1300×700 reference. `isResizable()` is non-virtual and *derived* (`!getFixedWidth().has_value() && !getFixedHeight().has_value()`), so making it derived let the compiler find every override that had to change when the old bool was removed.

**The inset helpers scale their edges only when the component is *not* transformed — and that condition is read, not re-derived.** `getBorderBounds()`/`getContentBounds()` (added 2026-07-30) branch on `juce::Component::isTransformed()` rather than on whether the component has a fixed axis. The two agree today, since `layoutRow()` is the only `setTransform()` call site in the codebase and it transforms exactly the fixed-axis children — but they are different questions, and asking the one that actually matters is what keeps the helper correct if anything else ever applies a transform. The underlying rule is the same single-application-point discipline that [`layoutRow()`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) enforces: a transformed component's `AffineTransform::scale(step)` already cascades to everything painted inside it, edges included, so scaling them again would square the step; an untransformed component renders 1:1 and must scale its own edges or they would stay full-size while the interface around them shrank.

This depends on a JUCE detail worth knowing: `setTransform()` with an identity transform *resets* the stored transform to null rather than storing an identity, so `layoutRow()` clearing a step of 1.0 correctly reports as untransformed. Verified against the pinned submodule's `juce_Component.cpp`, not assumed.

**Insets clamp to an empty rectangle rather than asserting.** A margin or padding wider than the box it is trimming yields zero width/height, never a negative one. Insets outgrowing their box is a layout outcome — a small component at a low downscale step — not a programming error, so it is not worth an assertion that would fire during ordinary resizing.

**`resolveTextHeight()` makes a config's `textHeight` a maximum rather than a fixed size** (added 2026-08-07). A component passes its authored `textHeight` and sets its font from what comes back; the value survives unchanged whenever the content box can hold it, and is capped to that box's height when it cannot. It lives here, next to the inset helpers, for two reasons: it is defined entirely in terms of `getContentBounds()`, and six configs carry a `textHeight` that will each want it as the box model rolls out — duplicating a clamp into six `paint()` methods is how the six quietly stop agreeing.

**The reason it exists is that the old meaning made a component correct only at its authored size.** `TextLabelDraggableComponent` asked for 18px text and was laid out into an 11px row; the font was derived from neither the box's width nor its height, so the text simply rendered outside its own box. Externalizing the number into a config (2026-07-26) had not touched that — it made the wrong number editable rather than making it right.

**Height only, never the measured width of the string — and the width half was explicitly rejected, not overlooked.** The original ruling asked for both constraints, and a width fit does guarantee nothing ever overflows either axis. It lost on two consequences that only appear once it is concrete: two components sharing one config would render at different sizes as soon as their text differed in length, and a live value would resize *mid-drag* as it crossed 9 to 10 or gained a minus sign. Text still overflowing a too-narrow box is accepted as the lesser problem, and is genuinely a different one — width allocation, wanting a measured-text minimum width wherever it bites, not font sizing.

**Consequence worth stating plainly:** a component whose content box collapses to zero resolves to a font height of `0`. That follows from the empty-rectangle clamp above and is deliberate — an invisible font, never an inverted one.

## History & evolution

**Extracted 2026-08-20**, from `BaseComponent`, as Chapter 1 of the layout-participant plan.

**What it was carved out of.** Before the extraction, `BaseComponent` owned the entire box model, and the slider and viewport families stood outside it by the JUCE constraint above. Those two families each re-declared a *pure virtual* `isResizable()` "for symmetry", with header comments instructing that the duplicated expression be kept identical to `BaseComponent`'s by hand.

**The finding that reshaped the work.** An audit for the 2026-08-19 grill checked that premise against the code and it did not hold. The re-declared `isResizable()` was **dead API**: implemented by exactly three concrete classes (`BoxSliderVerticalComponent`, `BoxSliderHorizontalComponent`, `ViewportHorizontalComponent`) and called by *nothing* — the only callers anywhere were unit tests exercising `BaseComponent`'s own version. Its documentation justified it as "letting callers treat the whole folder uniformly"; those callers did not exist.

**Why re-declaring more of the contract would have made that worse.** The box model's only consumer is `layoutRow()`, which took `std::vector<BaseComponent*>` (widened to `std::vector<LayoutParticipant*>` on 2026-08-20, which is what finally made this contract reachable) — so sliders and viewports could not be row members at all. Adding `getMarginKey()` to them would have given them margin support that the margin-consuming mechanism still could not reach: dead API a second time, produced by the same reasoning that produced the first. That is what turned the task from a contract-duplication question into a **capability** one, and the answer to "one pass or two?" into **one**, because a single base carries both contracts.

**The extraction was inert until `layoutRow()` was widened** (2026-08-20). Sharing the contract changed nothing observable on its own: the only thing that consumes it still took `BaseComponent*`, so a slider carrying a margin key still could not be a row member. Widening the parameter is the step that turned a shared declaration into a capability, and it is why the unit cases added alongside it matter more than their size suggests — a row mixing all three families **would not have compiled** before, so their existence is the proof, not their assertions.

## Open questions / friction with Plugin-vision

- **`applyFixedSizeFromConfig()` deliberately stayed on `BaseComponent`.** It calls `setSize()`, which is an action on a widget's own bounds rather than a query, and this class is query-only by design. Its three callers are all `BaseComponent` descendants. If a slider or viewport ever needs the same convenience, the question of whether a query-only base should gain an action is worth answering explicitly rather than by drift.

## Reference

- `virtual juce::Component& asComponent()` / `virtual const juce::Component& asComponent() const` — pure virtual; the only thing an implementer *must* provide. Every implementation is `return *this;`.
- `virtual std::optional<int> getFixedWidth() const` / `getFixedHeight() const` — default `std::nullopt` (the axis flexes). `std::optional<int>` end-to-end so "fixed, but no size given" is unrepresentable.
- `bool isResizable() const` — **non-virtual and derived**: `!getFixedWidth().has_value() && !getFixedHeight().has_value()`. No subclass can answer it inconsistently with the two getters.
- `virtual std::optional<ConfigKeys::EdgeType> getMarginKey() const` / `getPaddingKey() const` — default `std::nullopt`. This class resolves the key but never holds a config itself.
- `juce::Rectangle<int> getBorderBounds() const` — local bounds minus the margin. Resolved against current bounds every call, never cached; clamped non-negative; throws on a set-but-unpopulated key.
- `juce::Rectangle<int> getContentBounds() const` — `getBorderBounds()` minus the padding. Full band order is bounds → minus margin → border → minus padding → content, matching CSS.
- `int getTotalPaddingWidth() const` — left+right padding, resolved through the same scaling. Added 2026-09-03 for `MenuListComponent`, which sizes a column to fit a row's label and needs the row's *own* answer: resolving the edge config directly would miss the global scale step that `resolveEdges()` applies. Public for the same reason its margin counterpart is — a caller sizing something to fit this participant's content needs the number. There is deliberately no height counterpart yet; nothing reads one.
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

## getTotalPaddingHeight() (2026-09-30)

The vertical twin of `getTotalPaddingWidth()`, added so the output module can size its clip sub-panel to its toggles plus the panel's own padding.

## followsEditorScale() (2026-10-03)

A participant returning false keeps its authored size when the editor downscales, which the output section needs.

- 2026-11-09: the developer removed the editor-wide downscale because shrunk controls were too small to use and the ladder cost more than a smaller window is worth, so 1300×720 is now the default and minimum size; rejected: keeping the 0.5–1.0 ladder.
