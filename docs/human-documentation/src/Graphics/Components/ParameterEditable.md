# ParameterEditable

## Related docs
- Parent module doc: [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md).
- The contract it is modelled on, and the first of its kind here: [`docs/human-documentation/src/Graphics/Components/LayoutParticipant.md`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md).
- What it raises: [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md).
- Its two implementers: [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md) and [`docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md).
- [`docs/conventions.md`](docs/conventions.md) → "`ParameterEditable` is the second not-a-`juce::Component` contract" and "Right-click on a parameter control is taken by the parameter popup".
- [`docs/glossary.md#parameter-popup`](docs/glossary.md#parameter-popup) — the surface this raises.
- What its middle getter now returns: [`docs/human-documentation/src/Core/Parameters/EditableParameter.md`](docs/human-documentation/src/Core/Parameters/EditableParameter.md).

## Role
The contract a widget implements to say "I edit a parameter, and it can be typed into" — and the one place the right-click raise gesture and the popup's lifetime live.

## Design reasoning

**It is not a `juce::Component`, for exactly the reason [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) is not.** Three families need to raise this popup and cannot share a base class: [`KnobComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md) descends from `juce::Slider`, [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md) from `juce::Component`, and the harmonic bars from `juce::Slider` again but with no parameter of their own. A contract that derives no `Component` and reaches one through a virtual accessor is the shape that already solved this once, so this is the second instance of it rather than a new idea.

**No `Base` prefix**, following the same precedent: `Base` marks shared *scaffolding* under `BaseComponent`, and a contract is not scaffolding.

**Two alternatives were rejected, and both would have worked.** *A per-widget callback the owner answers* keeps a widget completely parameter-free — which genuinely matters for the harmonic bars — but `KnobComponent` and `TextLabelDraggableComponent` already own their parameter and would be routing through their owner for no reason, and the gesture logic gets restated per widget. *Each widget wiring the popup itself* is the smallest diff, and grows by one more copy the duplication those two already carry between them (drag state, gesture matching, listener plus `SafePointer` repaint).

**The raise helpers are concrete rather than pure virtual**, which is the same call `LayoutParticipant` made in being an abstract base rather than a pure interface: helpers built on the getters belong in one place, or each family reimplements them and they drift.

**Three getters, not two.** The plan specified the component and the parameter; the tempo turned out to be needed as well, because a typed note value has to resolve against the host's BPM and this contract must not reach for a global to get it. It is nullable and defaulted, so only an owner whose parameter can take a note value supplies one.

**`getEditableParameter()` returns an [`EditableParameter`](docs/human-documentation/src/Core/Parameters/EditableParameter.md), not a `juce::RangedAudioParameter`** (2026-08-28). A widget bound to bulk state now answers it exactly as one bound to a host parameter does, which is what lets the harmonic bars keep their popup while their values leave the APVTS. The change brought one lifetime rule with it, and it is not obvious: **the returned object must outlive this widget's popup.** The popup lives in this base, and a base is destroyed *after* the derived class's members — so an implementer that owns its editable as a member must dismiss the popup in its own destructor, before that member goes. `KnobComponent` and `TextLabelDraggableComponent` both do.

**`isPopupMenu()` rather than a raw button test**, because it is the cross-platform answer — on macOS it is also true for Ctrl+click, which is the same gesture there.

**`handleParameterPopupClick()` returns true even when no popup opened.** The gesture was a right-click either way, and letting it fall through to a drag would be worse than doing nothing.

**Raising while a popup is open replaces it**, so the two can never both exist. That is cheap: the popup is four child components and lives for one interaction.

**The dismissal hop is guarded on the raising component, not on this object.** `onDismiss` fires from inside the popup's own handlers, so destroying the popup synchronously would be destroying an object that is still executing — hence the `callAsync`. That hop opens a window in which the widget could be destroyed, and this class is not a `juce::Component`, so it cannot be tracked with a `SafePointer` directly. The `SafePointer` is on the component instead, which amounts to the same guarantee.

**It refuses to raise when the component is its own top-level component.** That is not defensive coding, it is the screenshot harness's exact situation — every entry is rendered in isolation — and parenting a popup to the very thing it was raised from would nest it inside the control.

## History & evolution

**Created 2026-08-25.** It has no predecessor: before it, no control in the plugin could be right-clicked, and nothing raised anything.

**The scope that shaped it was decided by an exclusion.** The envelope graph is deliberately not a raising surface, because every value its handles control already has a draggable label in the knob row directly beneath — a handle would be a second route to the same number, adding a gesture without adding reach. With the graph out, every remaining surface binds exactly one parameter, which is what makes the popup's "exactly one parameter" subject true rather than a simplification. The awkward two-parameter case — the `DecayEnd` handle, which sets decay time horizontally and sustain level vertically — disappears with it.

**It cost one build failure worth recording.** Holding a `unique_ptr` to a forward-declared `ParameterPopupComponent` needs *both* the constructor and the destructor defined out of line, not just the destructor — the implicit constructor needs the deleter for the exception-unwind path. MSVC's error names only `~unique_ptr`, which points at the destructor that was already correct. See [`docs/lessons.md`](docs/lessons.md).

## Open questions / friction with Plugin-vision

- **The popup is owned per-widget, and every implementer therefore carries a `unique_ptr`.** That is deliberate — the rejected alternatives were a single instance owned by `PluginEditor` (needing a route from the mixin to it, either threaded through every constructor or a lookup assuming the top-level component's type) and a singleton manager (reserved for open-ended per-key runtime registration, and singleton UI state outlives an editor being reopened). But it does mean two popups can exist at once if two different widgets are right-clicked without the first dismissing, and only the outside-click dismissal keeps that from happening in practice.
- **There is no outside-click dismissal yet.** The menu list has an `OutsideClickWatcher` for exactly this; the popup does not, so it dismisses on Enter, Escape, or losing focus, and a click elsewhere dismisses it only because the field loses focus. Whether that is sufficient is a manual-testing question.
- **Nothing forces an implementer to call `handleParameterPopupClick()`.** A widget can implement the three getters, gain the contract, and never wire the gesture — and nothing would notice.

## Reference

- `ParameterEditable()` / `virtual ~ParameterEditable()` — both defined out of line, for the incomplete-type reason above.
- `virtual juce::Component* asEditableComponent() = 0` — this widget as a component. Every implementer returns `this`.
- `virtual EditableParameter* getEditableParameter() = 0` — the value this widget edits, or nullptr if it currently edits none. Must outlive this widget's popup.
- `virtual const TempoSource* getEditableTempo() const = 0` — the tempo a note value resolves against, or nullptr for the fallback.
- `bool raiseParameterPopup()` — builds the popup, positions it below-left of the anchor clamped to the top-level component, parents it and brings it to front. False when there is no parameter, or no top-level component distinct from the widget.
- `void dismissParameterPopup()` — removes and destroys the open popup. Safe when there is none.
- `bool handleParameterPopupClick(const juce::MouseEvent&)` *(protected)* — true for a right-click, meaning the caller should stop processing the event.
- `std::unique_ptr<ParameterPopupComponent> popup` *(private)* — owned; exists only between a raise and its dismissal.

## Source files

**Documents this file:**
- [`src/Graphics/Components/ParameterEditable.h`](src/Graphics/Components/ParameterEditable.h)
- [`src/Graphics/Components/ParameterEditable.cpp`](src/Graphics/Components/ParameterEditable.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EditableParameter.h`](src/Core/Parameters/EditableParameter.h)
- [`src/Graphics/Components/LayoutParticipant.h`](src/Graphics/Components/LayoutParticipant.h)
- [`src/Graphics/Units/ParameterPopupComponent.h`](src/Graphics/Units/ParameterPopupComponent.h)
- [`src/Graphics/Units/ParameterPopupComponent.cpp`](src/Graphics/Units/ParameterPopupComponent.cpp)
- [`src/Graphics/Components/InteractiveSlider/KnobComponent.h`](src/Graphics/Components/InteractiveSlider/KnobComponent.h)
- [`src/Graphics/Components/InteractiveSlider/KnobComponent.cpp`](src/Graphics/Components/InteractiveSlider/KnobComponent.cpp)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)
- [`src/Core/Timing/TempoSource.h`](src/Core/Timing/TempoSource.h)


## Parented to the navigation host (2026-10-04)

The popup is parented to the navigation host when there is one, opens in keyboard mode while navigation mode is on, and returns focus to the raising control when closed by Escape or Enter.

- 2026-11-09: a right-click while this control's popup is open closes it, because every menu trigger in the plugin toggles.
