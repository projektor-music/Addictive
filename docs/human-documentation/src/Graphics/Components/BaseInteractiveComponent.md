# BaseInteractiveComponent

## Related docs
- Parent: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md). Sibling family root: [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) (same *interactive* family, cannot share this branch — see below).
- Descendants: [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md), [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md), [`docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md), [`docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md), [`docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md).
- [`docs/conventions.md`](docs/conventions.md) → "Component family / base-class structure".
- [`docs/glossary.md`](docs/glossary.md) → "Component family".
- [`docs/lessons.md`](docs/lessons.md) → 2026-07-05 entry (the diamond constraint that keeps this and the slider family apart).
- [`docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) — `getColor()` is the shared color-resolution logic both interactive families call.

## Role
The shared root of the "interactive" component family: everything whose color depends on hover/press state driven through `juce::Component`'s own mouse events (buttons, menu items/dropdown, drag-value labels). It owns hovering/pressed tracking, `onClick`, and the [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) lookup once, so no descendant re-implements them.

## Design reasoning

**It exists because that bookkeeping was confirmed byte-for-byte identical across four widgets.** Before this class, [`ButtonTextComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md), [`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md), [`MenuItemComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md), and [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md) each carried their own copy of hover/press tracking + color resolution; they were verified identical before being lifted here.

**The mouse handlers are `final`.** Every current descendant's behavior is fully covered by this shared implementation. `MenuDropdownComponent` wires its `toggle()` through `onClick` rather than overriding `mouseUp`; [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md), which needs its own drag gesture on top, tracks *its own* dragging state separately rather than overriding these. If a future descendant genuinely needs to override one, that's the signal to reconsider the `final`.

**It shares the *real* reusable logic with its slider sibling via a value object, not a common base.** `currentState()` maps pressed→`Select`, hovering→`Hover`, else `std::nullopt`; `resolveColor()` feeds that to `StateColorConfig::getColor()`. That `getColor()` — the [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md) lookup plus base/hover/select fallback — is the logic that actually matters, and it lives on `StateColorConfig` (a value object) precisely so this family and the slider family can share it without sharing a C++ inheritance branch.

**Two protected virtuals were added 2026-08-27, and they are a different kind of extension point from the callbacks.** `clicked()` is called from `mouseUp` before `onClick`; `currentState()` became `virtual`. Both exist for a descendant's **own state** rather than for a listener's behaviour, which is the line between them and `onClick`/`onHoverEnter`/`onMouseDown`: a latched button has to flip *itself* and paint *itself* differently at rest, and neither is expressible as a callback because both are things the component **is** rather than things it reports.

The `final` on the mouse handlers is untouched by that, and deliberately so. A descendant still cannot change *when* a click happens or what a press does to `pressed` — it can only add to what its own click means and what its own resting state paints. That keeps the property the `final` was for: hover and press behave identically on every component in the family.

**`clicked()` runs before `onClick`, not after.** `onClick` belongs to the owner, and an owner's handler reading a state the component is about to change would be a trap with no compiler help. Running the descendant's own bookkeeping first means the owner always observes the state the click produced. *Rejected:* letting a self-modifying descendant consume `onClick` — it is the owner's slot, and taking it would mean the owner could not have one.

**An overrider of `currentState()` is contractually required to consult this implementation first** and substitute only for the `std::nullopt` it returns. That is what stops a descendant quietly changing what hover or press look like on it alone, which is exactly the divergence this class was extracted to end.

**[`ButtonTextComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md) is the one documented exception, from 2026-09-03**, and the header says so rather than leaving the contract quietly false. A hover colour *replaces* a latched button's `Select` colour, so hovering hid whether the button was on for as long as the pointer was over it. That component reports press and latch only, and applies hover as a dim over whatever colour it resolved. The bar for a second exception is the same shape of reason -- a resting state a hover colour would contradict -- not a preference, and `isHovering()`/`isPressed()` exist so that such a descendant can read the flags without the members being widened.

**A third callback, `onMouseDown`, was added 2026-08-25, and it is the first one carrying the event.**
The four handlers being final has always meant "wire a callback rather than reaching for an override",
and the right-click that raises [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md)
is the first behaviour that had to know *which button* was pressed — something `onClick` cannot answer,
carrying no `MouseEvent`. So the asymmetry is deliberate rather than an inconsistency: it exists for
exactly the class of behaviour the other two cannot serve.

**It fires before the press bookkeeping and cannot veto it.** A right-click therefore still shows the
Select colour for as long as the button is held. That is an accepted cost rather than an oversight —
a brief flash costs less than a base class that has to reason about which of its own handlers a
descendant wanted skipped. **The rejected alternative was un-finaling `mouseDown`**, which would have
matched the slider sibling (whose `mouseDown`/`mouseUp` are not final, with a documented chaining
requirement) — but it introduces that same forgot-to-chain hazard to a family with more descendants,
where a callback has none.

**A click handler may destroy the component it was invoked from (2026-09-03).** This was not true
before, and the plugin's only crash bug is what proved it: selecting *View → Measured* in the waveform
display's menu ran a handler that rebuilt that same menu, which destroyed the row whose `mouseUp` was
still on the stack — and `mouseUp` then called `repaint()` on it. Two lines make it survivable: a
`juce::Component::SafePointer` held across the handler, and a **stack copy of `onClick`** made before
calling it, because a handler that destroys the component destroys that `std::function` member while
its own body is executing.

The fix went here rather than in the one caller on purpose. "Switch the view, then re-ask the view what
options it has" is a reasonable thing for a handler to do, so the base has to survive it rather than
every caller having to know not to write it — fixing only the caller leaves the same landmine for the
next one. **Rejected: deferring the callback with `juce::MessageManager::callAsync`.** It would also
work and is the more common reflex, but it cannot be unit-tested without pumping a message loop inside
a `juce::UnitTest`, which would make the regression test for the plugin's only crash bug the most
fragile test in the suite — and it makes visible ordering depend on message-loop timing for no gain,
since the synchronous version is already safe.

**The `SafePointer` is the cheaper half; the copied callback is the load-bearing one.** The crash the
developer saw came from the trailing `repaint()`, which the `SafePointer` alone would stop — but
calling through the member `onClick` is undefined behaviour the moment the handler frees it, and no
guard after the fact can help with that.

## History & evolution

**Born from the 2026-07-04 cached-color fix, formalized in the 2026-07-05 consolidation.** The four interactive widgets first cached resolved colors on mouse events (`current*` members, `paint()` only reading the cache). That was abandoned (`9e5666e`, 2026-07-04): a future live skin edit + `repaint()` would redraw *stale* colors whenever the mouse wasn't over the widget, because `paint()` never did the lookup. The successor — `pressed`/`hovering` flags + a `resolveColor()` helper called fresh from `paint()` — was chosen because [`TextLabelStaticComponent`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md) (written later, once the config system matured) *already* resolved fresh in `paint()`; the fix brought the four older widgets up to that existing standard rather than inventing a pattern. That fix left one question open — whether `resolveColor()` belongs on `StateColorConfig` itself — which `StateColorConfig::getColor()` (`5d5141a`) then answered, and this shared base is where the now-common flags + helper were lifted to.

**The split from the slider family is a C++/JUCE constraint, not a taxonomy choice (2026-07-05, `docs/lessons.md`).** The box sliders belong to the *same* conceptual family (hover/press-driven color) but need real `juce::Slider` API, and a class can't cleanly multiple-inherit both a `Component`-rooted base and `juce::Slider` — JUCE doesn't declare `Component` as a virtual base in `Slider`, so combining them produces two ambiguous `Component` subobjects (verified directly against the pinned JUCE source). So [`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) is a standalone sibling that duplicates a few lines of hover/press bookkeeping but calls the same `StateColorConfig::getColor()`.

**Forward note (2026-07-23 grill, not history):** this class is the liked home for per-component keyboard/accessibility identification, but it "might need to reach more broadly — it should likely also include select panels for the navigation." Recorded as an open forward-consideration for the §10 keyboard-nav work, not a settled fact.

## Open questions / friction with Plugin-vision
- **Accessibility identification may need to reach beyond interactive leaf widgets** (see the forward note). If navigable *panels* need the same handling, this family's boundary is wrong for it and the seam should move.
- The `final` on the mouse handlers is a bet that no descendant needs its own mouse-event behavior; the first one that does forces a revisit. The 2026-08-27 latch did **not** force it: it needed a hook inside `mouseUp` rather than a replacement for it, which is what `clicked()` is.
- **Nothing enforces the `currentState()` override contract.** A descendant that ignores the base's answer instead of falling through to it would silently give itself different hover or press behaviour from every other component in the family, and no compiler or test would notice.

## Reference

Every member of `BaseInteractiveComponent`, one line each:

- `BaseInteractiveComponent() = default` / `~BaseInteractiveComponent() override` — trivial ctor; empty dtor. **Deliberately kept while the 17 leaf classes lost theirs (2026-08-08):** an out-of-line destructor definition anchors the vtable to one translation unit instead of emitting it in every one, which is a property only a polymorphic base has. See `docs/conventions.md` → "Empty destructors".
- `std::function<void()> onClick` *(public)* — fired from `mouseUp` if set, through a stack copy. A handler may destroy the component, and may reassign or clear this callback while it runs.
- `void mouseDown(const juce::MouseEvent&) final` — sets `pressed = true`, repaints.
- `void mouseUp(const juce::MouseEvent&) final` — clears `pressed`, calls `clicked()`, fires `onClick`, repaints, in that order. Holds a `SafePointer` across all of it and copies `onClick` to the stack, so a handler that destroys this component is safe; the repaint is then skipped.
- `void mouseEnter(const juce::MouseEvent&) final` / `mouseExit(...) final` — set/clear `hovering`, repaint.
- `virtual void clicked()` *(protected)* — a no-op here. Called from `mouseUp` **before** `onClick`, so a self-modifying descendant updates its own state before the owner's handler reads it.
- `virtual std::optional<StateColorConfig::State> currentState() const` *(protected)* — pressed→`Select`, hovering→`Hover`, else `std::nullopt`. An overrider must consult this implementation first and substitute only for its `std::nullopt`.
- `juce::Colour resolveColor(ConfigKeys::StateColorType key) const` *(protected)* — `ConfigFactory::getStateColorConfig(key).getColor(currentState())`.
- `bool isHovering() const noexcept` / `bool isPressed() const noexcept` *(protected)* — the raw flags, for a descendant rendering hover as something other than a colour state. Added 2026-09-03 for `ButtonTextComponent`'s dim; accessors rather than widening the members, so the state stays read-only to descendants.
- `bool hovering = false` / `bool pressed = false` *(private)* — interaction state.
- *(private)* `JUCE_DECLARE_NON_COPYABLE(BaseInteractiveComponent)`.

## Source files

**Documents this file:**
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/BaseInteractiveComponent.cpp`](src/Graphics/Components/BaseInteractiveComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.cpp`](src/Graphics/Components/BaseInteractiveSliderComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.cpp`](src/Graphics/Components/Interactive/MenuDropdownComponent.cpp)
- [`src/Graphics/Components/Interactive/MenuItemComponent.h`](src/Graphics/Components/Interactive/MenuItemComponent.h)
- [`src/Graphics/Components/Interactive/MenuItemComponent.cpp`](src/Graphics/Components/Interactive/MenuItemComponent.cpp)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)

## Keyboard navigation (2026-10-04)

- `performClick()` was split out of `mouseUp()` so Enter and Space run exactly what a click runs, including its survival of a handler that destroys the component.
