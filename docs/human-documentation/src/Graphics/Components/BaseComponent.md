# BaseComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the `Components/` folder reasoning; this is the folder's architectural root.
- [`docs/human-documentation/src/Graphics/Components/LayoutParticipant.md`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) — the layout contract and box model this class inherits (extracted from it 2026-08-20). Anything about fixed-size getters, margin/padding keys, the inset helpers or `resolveTextHeight()` lives there now, not here.
- Sibling bases: [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) (derives `BaseComponent`), [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) and [`docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md) (stand *outside* this hierarchy by a JUCE constraint, but honor the same `isResizable()` contract).
- [`docs/conventions.md`](docs/conventions.md) → "Component family / base-class structure" — the mechanical spec of the hierarchy, `layoutRow()`, the per-axis fixed-size getters, and the global downscale step. This doc holds the *why*/*history*; that section holds the current rules.
- [`docs/glossary.md`](docs/glossary.md) → "Component family", "Per-axis fixedness", "Scale step / ladder".
- [`docs/lessons.md`](docs/lessons.md) → 2026-07-05 entry — the C++ diamond constraint that forced the three sibling bases rather than one.
- [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) — the first production consumer of `layoutRow()`/the per-axis getters (`OvertoneComponent`'s `[tuningPanel, harmonicEditor]` row).

## Role
The universal root of every `Graphics/Components/` widget and every `Graphics/Units/` composite. Since 2026-08-20 it owns two things: the shared `layoutRow()` space-distribution mechanism (FlexBox + the editor-wide downscale step), and `applyFixedSizeFromConfig()`. The layout *contract* it used to declare — the per-axis fixed-size getters, the margin/padding keys, the inset helpers and `resolveTextHeight()` — now comes from [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md), which this class inherits alongside `juce::Component`. It remains the `juce::Component` family root; what changed is that the contract is no longer exclusive to that family.

## Design reasoning

**A base class over composition — because three cross-cutting concerns each need exactly one home, not one per component.** `BaseComponent` exists so that per-instance keyboard-focus/accessibility identification, a uniform "is this resizable" query, and (for `Units/`) default-size-from-config each live in a single place shared by every widget, instead of being re-plumbed into each one. See History below for why composition was proposed first and rejected.

**A base class exposes a *query*; it never acts on its own bounds.** `isResizable()` (and the two per-axis getters) is consulted by whatever parent is doing layout — `BaseComponent` never rewrites its own bounds from it. This keeps a single source of truth for a component's bounds: its parent's `resized()`. `layoutRow()` is the deliberate counterpart to that rule — the base class *does* own the space-distribution algorithm, but a parent still calls it explicitly from its own `resized()`; the base never hijacks `resized()` itself.

**`applyFixedSizeFromConfig()` must be called from the *end of each concrete class's own constructor*, never a base constructor.** A virtual call during base construction dispatches to the base implementation, not the derived override, so `getFixedWidth()`/`getFixedHeight()` only resolve correctly once the derived constructor is running. This is the one sharp footgun in the class and is called out in the header comment too.

**`layoutRow()` takes `LayoutParticipant*`, but stays a `BaseComponent` member** (2026-08-20). Only a parent lays out a row, and a parent doing so is always a `BaseComponent`, so moving the method onto [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) would have widened that class's contract for no caller. Only the *parameter* changed. Note the asymmetry this creates for callers: a `BaseComponent*` converts implicitly, so no existing call site needed touching, but a `std::vector<BaseComponent*>` does **not** convert to `std::vector<LayoutParticipant*>` — vectors of different element types are unrelated types — so any caller holding one has to declare it as the participant type instead. That is the entire migration cost, and it fell only on tests.

**The global downscale step is applied at exactly *one* point per component, and since 2026-09-07 that point has a name: `applyScaledFootprint()`.** Every fixed-axis child renders at `GlobalScaleManager::getInstance().getScale()` via a uniform `AffineTransform::scale()`; the child's own logical bounds are pre-divided by the step so the *transformed* footprint lands on the slot the layout intended. A single application point per component is the whole point — see History for the compounding double-scale bug that this structure exists to make impossible.

**Why the rule was extracted out of `layoutRow()`'s loop (2026-09-07).** [`EffectsStripComponent`](docs/human-documentation/src/Generate/Overtone/Units/EffectsStripComponent.md) places its locked slot itself — that slot is not a row member, it is one child placed against arithmetic the strip owns — so it needed the same footprint-and-transform rule. The choice was a second copy or an extraction, and a second copy of *this particular* rule is the worst option available: the compounding double-scale bug below is exactly what a second, independently-maintained application point reintroduces. *Rejected: leaving the rule inline and letting the strip call `setBounds()` with a scaled rectangle* — that is what the strip was already doing, and it is the bug, because a fixed-size child placed that way keeps its authored logical size at the wrong scale. The extraction is behaviour-preserving by construction: `layoutRow()`'s loop body became one call, so every existing layout case in `BaseComponentLayoutRowTests` is its regression test.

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
- `juce::Component& asComponent()` / `const juce::Component& asComponent() const` *(override)* — both `return *this;`. The only thing [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) requires of an implementer, and the hop its box maths uses to reach `getLocalBounds()`/`isTransformed()`.
- `virtual void layoutRow(children, bounds, direction = row, fixedChildAlignment = flexStart)` — arranges `LayoutParticipant*` children (widened from `BaseComponent*` on 2026-08-20, so a row may mix panels, sliders and viewports) along `direction` via FlexBox: a flex axis gets `flexGrow=flexShrink=1` (even split), a fixed axis keeps its `getFixedWidth()`/`getFixedHeight()`; a fixed-cross-axis child is aligned (not stretched) via `fixedChildAlignment`. Applies the global downscale step (below) per fixed-axis child. `virtual` so a component can override the distribution strategy (e.g. weighted growth).
- `void applyFixedSizeFromConfig()` *(protected)* — `setSize(getFixedWidth().value_or(getWidth()), getFixedHeight().value_or(getHeight()))`; **must** be called from the end of each concrete constructor body (never a base constructor — virtual dispatch would resolve to the base getters).
- **Inherited from [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md), not declared here:** `getFixedWidth()`/`getFixedHeight()`, the derived `isResizable()`, `getMarginKey()`/`getPaddingKey()`, `getBorderBounds()`/`getContentBounds()`, `getTotalMarginWidth()`/`getTotalMarginHeight()`, `resolveTextHeight()`, and the private `resolveEdges()`/`removeEdges()` pair. See that doc for each one's contract.
- *(private)* `JUCE_DECLARE_NON_COPYABLE(BaseComponent)`.
- `static void applyScaledFootprint(LayoutParticipant& child, juce::Rectangle<int> footprint, float step)` *(protected)* — the single application point of the global downscale step, extracted from `layoutRow()`'s loop on 2026-09-07. Places `child` so it occupies `footprint` on screen while its own layout still runs at its authored size: logical bounds are `footprint` divided by `step` on all four components, except a fixed axis which is taken straight from its authored constant; then `AffineTransform::scale(step)`. A `step` of `1.0` or above clears any previous transform and sets `footprint` directly. Stateless, recomputed every pass, no hysteresis. `static` because it needs no state of the parent's; `protected` because only a parent places a child.
- *(in `layoutRow()`)* the step read = `GlobalScaleManager::getInstance().getScale()`, once outside the loop and shared by every fixed-axis child; a child with no fixed axis gets `1.0` instead. Deriving a step per child from its own allotted space is what let two levels of the tree each apply one.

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

## The downscale opt-out (2026-10-03)

`layoutRow()` renders a fixed-axis child at step 1.0 when its `followsEditorScale()` is false, so its flexible siblings absorb the difference.

## Keyboard navigation (2026-10-04)

- Every widget is now a `Navigable`, Transparent by default, which fills the keyboard-focus slot this class had reserved; `setNavigationRole()` also makes a stop want keyboard focus.
- A level reports the group role, a Transparent component the ignored role so its children are promoted, and a leaf its own kind's role.

- 2026-11-09: the developer removed the editor-wide downscale because shrunk controls were too small to use and the ladder cost more than a smaller window is worth, so 1300×720 is now the default and minimum size; rejected: keeping the 0.5–1.0 ladder.
