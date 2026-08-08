# BaseComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the `Components/` folder reasoning; this is the folder's architectural root.
- Sibling bases: [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) (derives `BaseComponent`), [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) and [`docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md) (stand *outside* this hierarchy by a JUCE constraint, but honor the same `isResizable()` contract).
- [`docs/conventions.md`](docs/conventions.md) → "Component family / base-class structure" — the mechanical spec of the hierarchy, `layoutRow()`, the per-axis fixed-size getters, and the global downscale step. This doc holds the *why*/*history*; that section holds the current rules.
- [`docs/glossary.md`](docs/glossary.md) → "Component family", "Per-axis fixedness", "Scale step / ladder".
- [`docs/lessons.md`](docs/lessons.md) → 2026-07-05 entry — the C++ diamond constraint that forced the three sibling bases rather than one.
- [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) — the first production consumer of `layoutRow()`/the per-axis getters (`OvertoneComponent`'s `[tuningPanel, harmonicEditor]` row).

## Role
The universal root of every `Graphics/Components/` widget and every `Graphics/Units/` composite: it gives them a per-axis fixed-size query (`getFixedWidth()`/`getFixedHeight()` + derived `isResizable()`), the shared `layoutRow()` space-distribution mechanism (FlexBox + editor-wide downscale), and the margin/padding box-model helpers (`getBorderBounds()`/`getContentBounds()`), so a parent can arrange a mix of fixed and flexible children uniformly and any component can inset its own drawing consistently.

## Design reasoning

**A base class over composition — because three cross-cutting concerns each need exactly one home, not one per component.** `BaseComponent` exists so that per-instance keyboard-focus/accessibility identification, a uniform "is this resizable" query, and (for `Units/`) default-size-from-config each live in a single place shared by every widget, instead of being re-plumbed into each one. See History below for why composition was proposed first and rejected.

**A base class exposes a *query*; it never acts on its own bounds.** `isResizable()` (and the two per-axis getters) is consulted by whatever parent is doing layout — `BaseComponent` never rewrites its own bounds from it. This keeps a single source of truth for a component's bounds: its parent's `resized()`. `layoutRow()` is the deliberate counterpart to that rule — the base class *does* own the space-distribution algorithm, but a parent still calls it explicitly from its own `resized()`; the base never hijacks `resized()` itself.

**`getFixedWidth()`/`getFixedHeight()` are `std::optional<int>`, the same type end-to-end as the config field they forward** — so the illegal state "fixed but no size" is unrepresentable. `std::nullopt` means the axis flexes; a value freezes it at that many pixels, authored against the 1300×700 reference. `isResizable()` is non-virtual and *derived* (`!getFixedWidth().has_value() && !getFixedHeight().has_value()`), so making it derived let the compiler find every override that had to change when the old bool was removed.

**`applyFixedSizeFromConfig()` must be called from the *end of each concrete class's own constructor*, never a base constructor.** A virtual call during base construction dispatches to the base implementation, not the derived override, so `getFixedWidth()`/`getFixedHeight()` only resolve correctly once the derived constructor is running. This is the one sharp footgun in the class and is called out in the header comment too.

**The global downscale step lives inside `layoutRow()` and is applied at exactly *one* point per component.** Every fixed-axis child renders at `GlobalScaleManager::getInstance().getScale()` via a uniform `AffineTransform::scale()`; the child's own logical bounds are pre-divided by the step so the *transformed* footprint lands on the slot the layout intended. A single application point per component is the whole point — see History for the compounding double-scale bug that this structure exists to make impossible.

**The inset helpers scale their edges only when the component is *not* transformed — and that condition is read, not re-derived.** `getBorderBounds()`/`getContentBounds()` (added 2026-07-30) branch on `juce::Component::isTransformed()` rather than on whether the component has a fixed axis. The two agree today, since `layoutRow()` is the only `setTransform()` call site in the codebase and it transforms exactly the fixed-axis children — but they are different questions, and asking the one that actually matters is what keeps the helper correct if anything else ever applies a transform. The underlying rule is the same single-application-point discipline as above: a transformed component's `AffineTransform::scale(step)` already cascades to everything painted inside it, edges included, so scaling them again would square the step; an untransformed component renders 1:1 and must scale its own edges or they would stay full-size while the interface around them shrank.

This depends on a JUCE detail worth knowing: `setTransform()` with an identity transform *resets* the stored transform to null rather than storing an identity, so `layoutRow()` clearing a step of 1.0 correctly reports as untransformed. Verified against the pinned submodule's `juce_Component.cpp`, not assumed.

**Insets clamp to an empty rectangle rather than asserting.** A margin or padding wider than the box it is trimming yields zero width/height, never a negative one. Insets outgrowing their box is a layout outcome — a small component at a low downscale step — not a programming error, so it is not worth an assertion that would fire during ordinary resizing.

**`resolveTextHeight()` makes a config's `textHeight` a maximum rather than a fixed size** (added 2026-08-07). A component passes its authored `textHeight` and sets its font from what comes back; the value survives unchanged whenever the content box can hold it, and is capped to that box's height when it cannot. It lives here, next to the inset helpers, for two reasons: it is defined entirely in terms of `getContentBounds()`, and six configs carry a `textHeight` that will each want it as the box model rolls out — duplicating a clamp into six `paint()` methods is how the six quietly stop agreeing.

**The reason it exists is that the old meaning made a component correct only at its authored size.** `TextLabelDraggableComponent` asked for 18px text and was laid out into an 11px row; the font was derived from neither the box's width nor its height, so the text simply rendered outside its own box. Externalizing the number into a config (2026-07-26) had not touched that — it made the wrong number editable rather than making it right.

**Height only, never the measured width of the string — and the width half was explicitly rejected, not overlooked.** The original ruling asked for both constraints, and a width fit does guarantee nothing ever overflows either axis. It lost on two consequences that only appear once it is concrete: two components sharing one config would render at different sizes as soon as their text differed in length, and a live value would resize *mid-drag* as it crossed 9 to 10 or gained a minus sign. Text still overflowing a too-narrow box is accepted as the lesser problem, and is genuinely a different one — width allocation, wanting a measured-text minimum width wherever it bites, not font sizing.

**Consequence worth stating plainly:** a component whose content box collapses to zero resolves to a font height of `0`. That follows from the empty-rectangle clamp above and is deliberate — an invisible font, never an inverted one.

## History & evolution

**Ancestry (pre-repo, 2025 — recovered from the old `projektor-music/Addictive` repo's design vault).** `BaseComponent` is the direct descendant of an abandoned custom-graphics-library design, `BaseUIComponent`, sketched in the project's very first design notes (mostly written before any code existed). That design paired a **16-primitive component taxonomy** (`Knob`/`Switch`/`Dot`/`Line`/shape primitives/`Container`/`Window`/…) with **percentage-normalized layout** against a fixed reference resolution — and that reference is the **origin of today's 1300×700**. Almost none of the taxonomy was ever built (only the widgets with a real consumer — `Button`, `Panel`, `BoxSlider`, `Viewport` — survived, later renamed function-first). The taxonomy was never a design that got replaced; it was a naïve wishlist written before the developer had re-learned what JUCE components actually require. The lineage that *did* carry forward is `BaseUIComponent` → today's `BaseComponent` + `layoutRow()` + **absolute pixels** (see the `Components/`/`Graphics/` module docs for the percentage→FlexBox story).

**The decisive reversal: composition was proposed, and rejected (2026-07-05 component-manager consolidation grill).** The original draft of that plan asked whether [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) should retire subclassing *in favor of composition*, and **recommended composition**. Mid-grilling the developer pushed back with the argument that won: three cross-cutting needs were coming regardless — per-instance keyboard-focus/accessibility ID, a uniform `isResizable()` query, and default-size-from-config for `Units/` — and each needs exactly **one** home, which argues for a shared base class, not composition. That reversal reshaped everything downstream and is invisible from the code alone. It was also the resolution of a real prior *mixed inheritance/composition mess* (a short composition period after the 2025 inheritance-from-day-one start), not a fresh idea shot down — the codebase landed back on the framework-native choice (JUCE is inheritance-native) that had been the instinct all along.

**The *need* was identified while designing resizes; the *class* was built in the manager consolidation (developer, 2026-07-23 grill).** "The actual need for the `BaseComponent` itself was identified in the design stage of the resizes implementation," with the benefit that "it simplified the implementation of shared functionality massively." The resize-driven cross-cutting needs (uniform is-resizable query, default-size-from-config) are what forced a shared base; the base class was then *built* in the 2026-07-05 component-manager plan (`5d5141a`/`3aabe4f`) even though its need was surfaced by the resizes design one day later.

**No `BaseUnit` intermediate (settled 2026-07-06, resizes grill).** `Units/` widgets derive `BaseComponent` *directly*. A `BaseUnit` layer was considered and rejected as adding nothing beyond what `BaseComponent` already provides — recorded in the header comment.

### How the layout mechanism evolved

**`layoutRow()` added (2026-07-06, consolidation plan Ch. 6), then reworked per-axis (2026-07-10, resizes §4.2).** It began as the shared FlexBox space-distribution helper. The per-axis rework replaced the whole-component `bool resizes` flag (see the `Configs/` history in the plan: a single bool can't express "fixed width, flexible height," exactly what the tuning row needed) with the `std::optional<int>` per-axis model. `applyFixedSizeFromConfig()` originally *memoized* the first observed size; that default was dropped in the rework — a component with a real fixed size simply overrides the getters to forward its config.

**Global downscale: local+global (2026-07-10) → global-only (2026-07-12), to kill a compounding bug.** The first downscale mechanism computed a step per component from *its own* allotted rectangle (`selectScaleStep()`) and composed it with a global step (`effectiveScaleStep()`).

It was removed the same day it surfaced a real bug. [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) propagated its own *local* step outward through `getFixedWidth()`; [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md)'s `layoutRow()` then treated that already-shrunk value as an authored fixed size and scaled it *again* — two multiplicative steps compounding into a far smaller final scale than either alone.

**The global-only model has exactly one transform application point per component, so this class of bug cannot recur by construction.** The removed implementation and its tests are in the git history around 2026-07-12 if a genuinely local starvation need ever resurfaces — redesign from scratch against this lesson rather than resurrecting it verbatim.

**Accessibility/keyboard-focus identification is designed but not yet implemented here.** The header notes the intent (JUCE's `setWantsKeyboardFocus` + a per-component `AccessibilityHandler`, per `plugin-vision.md` §10, now LOCKED there). It is deliberately absent from this class for now; inheritance makes it cheap to add later without a wider refactor. A forward note from the 2026-07-23 grill: [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) is the liked home for that identification, but it "might need to reach more broadly — it should likely also include select panels for the navigation," so the accessibility base may eventually need to cover some panels, not only interactive leaf widgets. Recorded as an open forward-consideration, not a settled fact.

## Open questions / friction with Plugin-vision
- **Where accessibility/keyboard identification lands** is not final (see the last History note): `BaseInteractiveComponent` is the current lean, but it may need to reach navigable *panels* too, which would put some of it on `BaseComponent` or a new seam. Decide during the §10 keyboard-nav/accessibility build.
- The whole hierarchy is held **provisional-pending-demo** by the developer (the project-wide go-&-fix-later posture, see `_module.md`): the base-class-vs-composition choice is explicitly one of the things the finished demo is the checkpoint to re-evaluate.

## Reference

Every member of `BaseComponent`, one line each:

- `BaseComponent() = default` — trivial; no config, no state of its own.
- `~BaseComponent() override` — empty; default teardown. **Deliberately kept while the 17 leaf classes lost theirs (2026-08-08):** an out-of-line destructor definition anchors the vtable to one translation unit instead of emitting it in every one, which is a property only a polymorphic base has. See `docs/conventions.md` → "Empty destructors".
- `virtual std::optional<int> getFixedWidth() const` / `getFixedHeight() const` — default `std::nullopt` (axis flexes); a concrete component overrides to forward its config's fixed field. Meaningless to call directly for a layout decision — consult `isResizable()` or read both and branch per-axis as `layoutRow()` does.
- `bool isResizable() const` *(non-virtual, inline)* — derived: true iff both axes flex. A parent consults it; the class never uses it to touch its own bounds.
- `virtual void layoutRow(children, bounds, direction = row, fixedChildAlignment = flexStart)` — arranges `BaseComponent*` children along `direction` via FlexBox: a flex axis gets `flexGrow=flexShrink=1` (even split), a fixed axis keeps its `getFixedWidth()`/`getFixedHeight()`; a fixed-cross-axis child is aligned (not stretched) via `fixedChildAlignment`. Applies the global downscale step (below) per fixed-axis child. `virtual` so a component can override the distribution strategy (e.g. weighted growth).
- `void applyFixedSizeFromConfig()` *(protected)* — `setSize(getFixedWidth().value_or(getWidth()), getFixedHeight().value_or(getHeight()))`; **must** be called from the end of each concrete constructor body (never a base constructor — virtual dispatch would resolve to the base getters).
- `virtual std::optional<ConfigKeys::EdgeType> getMarginKey() const` / `getPaddingKey() const` — default `std::nullopt` (no inset); a concrete component overrides to forward its config's key. Same forwarding shape as the fixed-size getters, so `BaseComponent` resolves keys without ever holding a config.
- `juce::Rectangle<int> getBorderBounds() const` — `getLocalBounds()` minus the margin: the box the border is drawn on. Resolved against current bounds every call, never cached.
- `juce::Rectangle<int> getContentBounds() const` — `getBorderBounds()` minus the padding: the box the component's own internals occupy. The band order is bounds → margin → border → padding → content, matching CSS. Callable from any hand-written `resized()`/`paint()`; `layoutRow()` is one caller among many rather than the owner.
- `int getTotalMarginWidth() const` / `getTotalMarginHeight() const` — left + right, and top + bottom, scaled as the bounds helpers scale them. For a parent sizing a slot: a margin lives *inside* the child's bounds, so a slot of exactly the intended render size renders that size minus the margin — add these to space the child instead of shrinking it.
- `juce::BorderSize<int> resolveEdges(key) const` *(private)* — resolves one optional key to its [`EdgeConfig`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) and scales the four edges, as the single place both the trimming and the extent accessors get their numbers. All-zero for `std::nullopt`; throws on a key that was never populated, the same contract every config getter carries.
- `juce::Rectangle<int> removeEdges(bounds, key) const` *(private)* — trims `resolveEdges(key)` off `bounds`, clamping to a non-negative size. Deliberately not `BorderSize::subtractedFrom()`, which does not clamp and would hand back a negative size for an inset wider than its box.
- *(private)* `JUCE_DECLARE_NON_COPYABLE(BaseComponent)`.
- *(in `layoutRow()`)* the global downscale step = `GlobalScaleManager::getInstance().getScale()`; applied via `AffineTransform::scale(step)` with logical bounds pre-divided by `step` so the transformed footprint lands on the intended slot; a step of `1.0` clears any previous transform; recomputed statelessly every pass, no hysteresis.

## Source files

**Documents this file:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/BaseInteractiveComponent.cpp`](src/Graphics/Components/BaseInteractiveComponent.cpp)
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/Generate/Overtone/TuningPanelComponent.h`](src/Generate/Overtone/TuningPanelComponent.h)
- [`src/Generate/Overtone/TuningPanelComponent.cpp`](src/Generate/Overtone/TuningPanelComponent.cpp)
