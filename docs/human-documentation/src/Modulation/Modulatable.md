# Modulatable

## Related docs

- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/ModulationUiState.md`](docs/human-documentation/src/Modulation/ModulationUiState.md)
- [`docs/human-documentation/src/Modulation/ModulationRouter.md`](docs/human-documentation/src/Modulation/ModulationRouter.md)
- [`docs/human-documentation/src/Modulation/ModulationTargets.md`](docs/human-documentation/src/Modulation/ModulationTargets.md)
- [`docs/human-documentation/src/Graphics/Components/ParameterEditable.md`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md)
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md)
- [`docs/conventions.md`](docs/conventions.md)
- [`docs/glossary.md#armed-drag`](docs/glossary.md#armed-drag)
- [`docs/glossary.md#armed-modulator`](docs/glossary.md#armed-modulator)
- [`docs/glossary.md#modulation-focus`](docs/glossary.md#modulation-focus)

## Role

What a control implements to be a modulation target: one gesture, one display, one wiring call.

## Design reasoning

**It is a mixin of exactly the shape
[`ParameterEditable`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md) already
is, and for the same recorded reason.** The families that need it derive from different JUCE
classes — `KnobComponent` from `juce::Slider`, the other two from `juce::Component` — so they cannot
share one Component branch, and it reaches its component through `asModulatableComponent()`. The
alternative, each widget wiring the arc and the armed drag itself, is the smallest diff today and one
more copy of the duplication those widgets already carry between them.

**It lives in `Modulation/` rather than in `Graphics/`, and a widget depending on it is not a
layering violation.** `Modulation/` sits beside the three section folders and looks like one, but
`conventions.md` records that it is shared infrastructure present in every plugin target and never
carved out alone — so a widget may depend on it exactly the way it already depends on `Core/`. The
alternative loses on its own terms: a mixin in `Graphics/` would name `ModTarget` and the router,
which would make the *widget library* un-carvable instead.

**Opt-in is what makes it safe to add to a family.** Until `wireModulation()` is called, `state` is
null and every handler declines — so adding the mixin to `ButtonTextComponent` changed nothing about
any of the dozens of buttons nobody wires.

**A Shift drag with nothing to adjust still consumes the gesture.** Falling through to a value drag
was the other option and is worse: the modifier would then mean "adjust the modulator" or "move the
value" depending on state the user cannot see from the control. Consuming it makes the worst outcome
of a mis-aimed Shift drag *nothing*, which is what `conventions.md` records the Shift rule as being
for.

**The gesture source is captured at mouse-down rather than read per event.** Disarming mid-drag — by
Escape, or by a chip click that cannot happen while the button is down — would otherwise retarget a
drag already in progress.

**`getModulationDragPixels()` is a virtual with a working default rather than a constant.** A knob's
config already states pixels per full range and a value field's states value per pixel; using each
family's own number means assigning a modulator feels like the same drag as setting the control.
A toggle button has no drag arithmetic at all, which is what the `Constants::modulationDragPixels`
default is for — and being the fallback is why that number lives on `Constants` rather than on a
config nobody would know to read.

**The live marker rides `DomainStateWatcher::watchTick()` at a divisor of 1.** What it follows is a
value the audio thread publishes, which has no version counter to compare against, and it is the one
display in the plugin whose whole job is to be current. A control nothing drives costs one lookup per
tick and no repaint; the trailing edge still repaints once, so removing an assignment clears the
overlay rather than leaving it painted.

**The overlay takes one `reachNorm`, so a bipolar assignment's opposite excursion is not drawn.**
That is a stated limitation rather than an omission: one value cannot describe two, and what the
display is read for is the sign and magnitude of the drag.

**The depth drag is one authored distance, not a per-family virtual (2026-09-22).** `getModulationDragPixels()`
was a virtual with a working default, on the reasoning that a control which assigned at a different
speed from the speed it adjusts at would read as two different controls. That reasoning is recorded
here because it was tried and lost: reusing each family's value sensitivity made a depth a 150px drag
on a knob, 200px on the octave field and 2000px on coarse pitch, so the fields with the longest
deliberate value sweep became the ones a depth could not be set on in one gesture. `applyDrag()` now
reads `Constants::modulationDragPixels` directly, and the virtual is gone rather than defaulted — a
depth assignment is a gesture in its own right, and leaving the hook in place would invite the same
divergence back one override at a time.

### The overlay's two numbers are the ends of a band, not a start and a reach

`paintModulation()` computed its reach as `base + depth` whatever the assignment's polarity, so a
bipolar assignment drew a unipolar band: the half of the excursion that goes *below* the base was
simply missing from the picture. The band is now centred on the base for a bipolar assignment and
starts at it for a unipolar one, and the pair handed to `paintModulationOverlay()` was renamed
`baseNorm`/`reachNorm` → `fromNorm`/`toNorm` to say so.

**No implementation changed.** All three already drew `jmin` to `jmax` of the pair, which is what
made the rename a rename rather than a rework — and is why the contract now states the pair as two
ends rather than as a direction. An implementer is deliberately not told which polarity produced the
band it was given; both are drawn the same way.

## History & evolution

Created 2026-09-13, as chapter 2 of the modulation plan set's fifth plan.

Three shapes changed between the plan and the code, all in this session and all recorded in the
plan's Status:

- `handleModulationMouseUp()` lost its `MouseEvent` parameter. `TextLabelDraggableComponent`'s
  release hook is `BaseInteractiveComponent::onClick`, a plain callback with no event in it — and
  nothing about ending a gesture depends on where the pointer was.
- `wireModulation()` kept its two-argument shape because
  [`ModulationUiState`](docs/human-documentation/src/Modulation/ModulationUiState.md) took on the
  watcher, rather than every call site passing a second reference.
- The unmodulated value comes from `ModulationRouter::baseNormalised()` rather than a per-widget
  virtual, which is why the overlay hook has no "what is your value" question in it.

## Open questions / friction with Plugin-vision

**Removing an assignment is not a gesture here.** The vision puts it in the per-parameter popup's
modulator list, which is plan 6's subject; until that exists an assignment made by mistake can be
dragged to zero depth but not deleted.

**Only the focused modulator's assignment is ever drawn.** A control driven by three modulators shows
one at a time, and the vision's eventual answer — a stacked or summed display — is not designed.

## Reference

Exhaustive.

**Public:**

- `Modulatable()` / `~Modulatable()` — the destructor drops the listener and the tick.
- `wireModulation(state, target)` — opt-in; calling it twice repoints rather than re-registering.
- `asModulatableComponent()` — pure virtual; every implementer returns `this`.
- `getModulationTarget()` — which value this widget edits, or None.

**Protected:**

- `handleModulationMouseDown(e)` — resolves armed, then Shift; returns whether the press was claimed.
- `handleModulationMouseDrag(e)` — applies the drag; returns whether it was claimed.
- `handleModulationMouseUp()` — ends the gesture; takes no event.
- `paintModulation(g)` — the whole display path; draws nothing when unwired or unassigned.
- `getModulationDragPixels()` — virtual, defaulting to `Constants::modulationDragPixels`.
- `paintModulationOverlay(g, accent, baseNorm, reachNorm, liveNorm)` — pure virtual, per family.

**Private:**

- `Gesture` — None, Assign, Adjust, Inert.
- `modulationFocusChanged()` — repaints on a focus move.
- `refreshLiveMarker()` — what the tick fires.
- `applyDrag(e)` — pixels to depth, then one `assign()`.
- `state` — null until wired, which is what makes every handler decline.
- `target`, `gesture`, `gestureSource`, `gestureStartDepth`, `markerWasVisible`.

## Source files

**Documents this file:**

- [`src/Modulation/Modulatable.h`](src/Modulation/Modulatable.h)
- [`src/Modulation/Modulatable.cpp`](src/Modulation/Modulatable.cpp)

**Related — source for files this doc refers to:**

- [`src/Modulation/ModulationUiState.h`](src/Modulation/ModulationUiState.h)
- [`src/Modulation/ModulationRouter.h`](src/Modulation/ModulationRouter.h)
- [`src/Modulation/ModulationTargets.h`](src/Modulation/ModulationTargets.h)
- [`src/Graphics/Components/ParameterEditable.h`](src/Graphics/Components/ParameterEditable.h)
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/InteractiveSlider/KnobComponent.h`](src/Graphics/Components/InteractiveSlider/KnobComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Core/Parameters/DomainStateWatcher.h`](src/Core/Parameters/DomainStateWatcher.h)
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/Tests/UnitTests/ModulationGestureTests.cpp`](src/Tests/UnitTests/ModulationGestureTests.cpp)

## Keyboard navigation (2026-10-04)

- `nudgeModulationDepth()` is the Shift+arrow counterpart of the Shift and armed drags, and takes its step in pixels from its caller because `Modulation/` must not depend on `Graphics/`.


## isArmedForModulation (2026-10-04)

`isArmedForModulation()` answers whether a modulator is armed while the widget is wired, so a key step can assign it.

Since 2026-10-18 every family draws the focused band in the accent at `bandOpacity` and the live position in white, so a negative band over a grey value stays visible (TODO 2026-10-17, later testing).

`bandOpacity` rose from 0.5 to 0.75 so the focused modulator's band shows up stronger (TODO 2026-10-18).
