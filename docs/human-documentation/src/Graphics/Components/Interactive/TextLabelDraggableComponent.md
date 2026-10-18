# TextLabelDraggableComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — the interactive-family base this derives from. It does **not** override the base's `final` `mouseDown/Up/Enter/Exit`; the drag lives in `mouseDrag`, and the inherited `onClick` (fired by the base's `mouseUp`) is used as the gesture-ended hook.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the hardcoded-font-height gap listed there covered this file's `.withHeight(18.0f)`; closed 2026-07-26.
- [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md) — the sibling "drag to change a value" widget with the opposite implementation approach (it wraps `juce::Slider`; this one does not). Both implement the Ctrl-modifier convention, but **not identically**: this component reads modifiers live (`getCurrentModifiersRealtime()`), the box sliders read the event snapshot (`e.mods`), so Ctrl pressed part-way through a drag takes effect here and not there.
- [`docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) — the config this component styles from.
- What the displayed text and its unit suffix actually come from: [`docs/human-documentation/src/Core/Parameters/ParameterFormats.md`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md).
- [`docs/conventions.md`](docs/conventions.md) → "Content vs. style — keep config count low" — why the bound `juce::RangedAudioParameter&` is a constructor argument, never config data ("Live `juce` references... can never go in a value config").
- [`docs/conventions.md`](docs/conventions.md) → "Modifier keys — consistent meaning across every control" — the project-wide Ctrl-for-finer-control convention, which this component implements by dividing its sensitivity by `Constants::ctrlFineDragRatio`.

## Role
A vertical-drag text field bound to a `juce::RangedAudioParameter`, displaying its current value and letting the user drag up/down to change it — the field-level building block behind clusters like [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md).

## Design reasoning

**It no longer formats its own value — it asks the parameter, and that is the point.** Until 2026-08-24 `paint()` called `juce::String(parameter.convertFrom0to1(parameter.getValue()), config.getDecimalPlaces())`: the widget decided the precision, from config data, and printed no unit at all. It now draws `parameter.getText(parameter.getValue(), 0)` followed by `parameter.getLabel()`, with the space and suffix omitted when the label is empty. **Why the widget is the wrong place to decide:** the same parameter is displayed by the host's automation lane and (soon) by a typed-entry popup, neither of which can see a config — so anything decided here is a copy free to disagree with what the DAW shows. The precision and the unit now live on the parameter via [`docs/human-documentation/src/Core/Parameters/ParameterFormats.md`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md), and every display of it reads the one source. The `decimalPlaces` field left [`TextLabelDraggableConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) entirely in the same change.

**The suffix is omitted rather than rendered as a trailing space when a parameter is unitless.** `getLabel()` is empty for the normalised parameters (the envelope's three curves, harmonic volume and phase), and centred text with a trailing space is centred wrong — visibly so in a field this narrow.

**Value-change sensitivity and font height are both config-driven.** `sensitivity` (value change per pixel of vertical drag) lives on [`TextLabelDraggableConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) alongside the other style fields — a deliberate, properly-externalized parameter. Font height used to be the opposite case: `paint()` hardcoded `.withHeight(18.0f)` and the config had no text-height field to move it into. **Closed 2026-07-26** — `textHeight` was added to this config together with the three others sharing the gap, and `paint()` reads it (see `_module.md`).

**Then 2026-08-07 changed what that field *means*: `textHeight` is a maximum, not a fixed size.** Adding the field had externalized the number without fixing the underlying defect — the font was sized from the authored constant alone, derived from neither the box's width nor its height, so this component was only ever correct at the size it happened to be authored against. It was laid out into an 11px row while asking for 18px text, and simply rendered outside its own box. That was the long-standing clipping complaint against the coarse-pitch and frequency-offset fields.

`paint()` now calls [`BaseComponent::resolveTextHeight()`](docs/human-documentation/src/Graphics/Components/BaseComponent.md), which caps the authored value at the **content box's** height. **Height only — width was rejected.** The original ruling asked for both constraints, and fitting to width does guarantee nothing ever overflows; it was dropped once the consequence was concrete. This component's text is a live parameter value, so a width fit would resize it *mid-drag* as the value crossed 9 to 10 or gained a minus sign, and the two fields sharing the general `TuningTextLabelDraggable` config would render at different sizes whenever their values differed in length. A value that jitters in size while being dragged is worse than one that overflows a narrow box.

**That accepted cost came due on 2026-08-24, and is worth reading as the sequel to the paragraph above.** Adding a unit suffix widened every string by two or three characters, and `-100 ct` stopped fitting the cent field — `juce::Graphics::drawText` clips with an ellipsis rather than shrinking, so the field silently lost its unit at its widest value while looking perfectly fine at its default. The fix was in the *layout* ([`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) rebalanced its descriptor/field split), not here — the width-fitting rejection still stands for the same reason it always did. **What changed is that the overflow is now guarded:** the `TuningComponent_WidestValues` and `Ahdsr_WidestValues` screenshot baselines pose every readout at its widest legal string, which is the only thing that can catch this class of defect on a field that flexes.

**`paint()` also moved fully onto the box model in the same pass.** It used `fillAll()`, which floods the margin band and is the one call that silently defeats the model — now `fillRect(getBorderBounds())`. The outline draws on the border box too, and the text into `getContentBounds()`. Note that `drawRect` **contains** its stroke inside the rectangle rather than centring it on the path, so unlike the preset browser's rounded outlines, none of this component's stroke bleeds back into its margin.

**The drag reuses the base's interaction plumbing rather than tracking press state itself.** Because it derives [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) and leaves the base's `final` `mouseDown/Up` in place, the base's own `pressed` flag is already true for exactly the mouse-down-to-up span — i.e. the whole drag — so the inherited `resolveColor()` reflects "actively dragged" as `Select` with no bookkeeping here. The drag delta is computed in `mouseDrag` from `MouseEvent::getMouseDownPosition()` (not a hand-captured start Y), and the inherited `onClick` (fired unconditionally by the base's `mouseUp`) is wired in the constructor as the "gesture ended" hook. Note that the component genuinely resolves state through the base rather than only ever reading `.getBase()` — whether any hover or select role is actually *populated* is a `TextLabelDraggableConfig` decision, separate from whether the component can express one.

**It became a popup-raising surface on 2026-08-25.** Right-click opens [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md) over it, through [`docs/human-documentation/src/Graphics/Components/ParameterEditable.md`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md) -- the contract carries the gesture and the popup's lifetime, so this class contributes three getters and one wired callback. Two details are load-bearing rather than incidental:

- **The raise hangs off the base's new `onMouseDown` callback rather than an override**, because the four base mouse handlers are final -- which is the escape hatch that base documents for exactly this. `onClick` could not have served: it carries no `MouseEvent`, so it cannot tell a right-click from a left one.
- **`mouseDrag` refuses a right-button drag too.** JUCE applies no drag threshold, so a single unnoticed pixel of movement while right-clicking would otherwise move the value as well as opening the popup over it.

**Its constructor gained a nullable `const TempoSource*`, defaulted.** Only an owner whose parameter can take a typed note value has to supply one; the rest pass nothing, and note values then resolve against the fallback -- which they would refuse anyway on a unit that is not a duration.

**The drag can be skewed, and the gesture stays linear in drag space (2026-09-22).** A single
value-per-pixel sensitivity is the wrong shape for a field whose range is 512 wide: at 0.005
normalised per pixel the harmonic count moved about 2.5 harmonics per pixel everywhere, so the first
dozen values were simply unreachable. `dragSkewExponent` makes the parameter the skewed image of a
drag that is still linear — the pointer moves at one speed while the value it writes accelerates —
which buys single-step control at the bottom of the range without turning a full sweep into a 511px
drag. A linear config takes the arithmetic it always took rather than going through `pow()` at an
exponent of 1, because that is identity in theory and not always in floats, and every other field in
the plugin is linear. The rejected alternative — a second, finer sensitivity selected by a modifier —
would have made reaching harmonic 3 a thing the user has to know about.

**It no longer overrides the depth-drag distance (2026-09-22).** The field used to answer the
modulation mixin with the reciprocal of its own value sensitivity, so that assigning felt like
adjusting; that made a depth on coarse pitch a 2000px drag, and the depth gesture is now one authored
distance on every control.

## History & evolution

**One of the earliest interactive widgets** — its header is stamped `Created: 11 Jun 2026`, predating this git repo (first commit 2026-06-26) and the config system; it is the field-level draggable value control the additive-synth tuning fields were always built from. `TextLabelStaticComponent` was later split *out of* it (2026-07-01) when the `TuningComponent` redesign needed a read-only descriptor label — a single-functionality granularity split (see [`docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md)).

**Its drag was rebuilt onto the base's interaction model in the 2026-07-05 consolidation (Chapter 4).** Earlier it captured its own `dragStartY` and owned `mouseDown`/`mouseUp` to bracket the parameter change gesture. The rework had it derive `BaseInteractiveComponent`, keep the base's `final` `mouseDown/Up/Enter/Exit` as-is, and move the whole gesture into `mouseDrag` (using `getMouseDownPosition()`) + `mouseDoubleClick`, wiring the inherited `onClick` as the gesture-end hook. A deliberate side effect: the base's `pressed` tracking now spans exactly the drag, so drag-as-`Select` color resolution comes for free (see Design reasoning). Fields changed accordingly — `dragStartY` was dropped; `dragging` and a `dragSource` optional (for `enableUnboundedMouseMovement`, since `onClick` carries no `MouseEvent` to read `e.source` from) were added.

**The 2026-07-05 rework left one defect behind, fixed 2026-08-08.** Hanging the gesture *end* off `onClick` while the gesture *begin* lives in `mouseDrag()` put the two on different triggers: the base fires `onClick` from its `final` `mouseUp` **unconditionally**, drag or no drag, whereas `beginChangeGesture()` only runs if the mouse actually moved. So a plain click on any of the five tuning fields called `endChangeGesture()` with no matching begin, tripping `jassert (isPerformingGesture)` in `AudioProcessorParameter::endChangeGesture()` — JUCE's own comment there notes this "might be fine in most hosts, but it would be better to keep the calls matched."

**It needed a pixel-perfect click, which is why it was never actually observed in three weeks of use.** JUCE applies **no drag threshold**: `MouseInputSourceImpl::setPointerState()` sends `mouseDrag` whenever `newPointerState != lastPointerState` while a button is down (`lib/JUCE/modules/juce_gui_basics/detail/juce_MouseInputSourceImpl.h:299-310`). A single pixel of movement between press and release therefore calls `mouseDrag()`, which begins the gesture, which makes the following `endChangeGesture()` matched. Only a click with *literally zero* movement — a trackpad tap, or an unusually still mouse — reached the unmatched path. Combined with the assertion firing in Debug only and nothing in the automated suites synthesizing a click, that is the full reason it survived from July. **The rarity is not a reason it did not need fixing:** the failure mode is an assertion crash in a Debug session, at an unpredictable moment, with a cause that reads as unrelated to the click that triggered it.

The fix is a `if (!dragging) return;` guard at the top of the lambda, which works because `dragging` is the only state that can tell the two cases apart — `onClick` is a plain callback with no `MouseEvent` to inspect. **The guard also covers `dragSource`**, since that optional is only ever populated inside the same `if (!dragging)` branch of `mouseDrag()` that sets the flag, so a non-null `dragSource` implies `dragging`. `dragStartValue` was given an initialiser in the same pass; it was indeterminate before the first drag, harmless because it is only read while `dragging`, but one guard away from mattering.

**The deeper point is structural, not the one-line fix:** splitting a begin/end pair across two callbacks with different firing conditions is what created the bug, and the guard restores the pairing rather than removing the split. Anything else that hangs behaviour off the inherited `onClick` inherits the same hazard.

**It began following external parameter changes on 2026-08-08 (Chapter 6.6).** `paint()` had always read
the parameter fresh (`parameter.convertFrom0to1(parameter.getValue())`), so the value on screen was never
stale *data* — nothing simply ever told it to repaint. `repaint()` was reachable only from `mouseDrag()`
and `mouseDoubleClick()`, i.e. only when the user manipulated that exact label, so host automation, undo,
and any future preset load left the five tuning fields frozen at whatever they last showed.

**The listener went on this component rather than on `TuningComponent`, its only owner.** Fixing it at
the owner would have worked for today's single consumer and left every future one to remember the wiring;
fixing it here means the behaviour ships with the widget. Same shared-widget-over-owner-side-workaround
default used elsewhere in the project.

**It listens on the *parameter*, not on the APVTS — and that choice is what keeps the class
project-agnostic.** [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) uses
`juce::AudioProcessorValueTreeState::Listener`, which needs a `ParameterRegistry`/APVTS to register
against. `juce::AudioProcessorParameter::Listener` attaches to the bound parameter this class already
holds, so no plugin-specific dependency enters a `Graphics/Components/` class. The two mechanisms are
JUCE's own, not a project invention.

**The destructor came back, three commits after being deleted — and that is the convention working, not
against it.** The 2026-08-08 empty-destructor sweep removed this class's `~TextLabelDraggableComponent()`
because it did nothing. It now exists again because it does real work: `parameter.removeListener(this)`.
The rule was never "leaf classes have no destructor", it was "no *empty* destructor" — see
[`docs/conventions.md`](docs/conventions.md) → "Empty destructors".

**`parameterValueChanged` is called on the changing thread, which for host automation is the audio
thread.** It therefore cannot repaint directly. The `callAsync` lambda captures a
`juce::Component::SafePointer` rather than raw `this`, because **`removeListener()` stops future calls
but cannot recall one already queued** — the async hop can outlive the component. It also fires for this
component's own drags, which merely costs a redundant repaint.

## Open questions / friction with Plugin-vision

- ~~**Ctrl-for-finer-control isn't implemented here, and per `conventions.md` it should be.**~~ **Stale — it has been implemented for some time; corrected 2026-08-08.** `mouseDrag()` reads `ModifierKeys::getCurrentModifiersRealtime().isCtrlDown()` and divides `config.getSensitivity()` by `Constants::ctrlFineDragRatio`, satisfying the convention's finer-drag requirement. **The read is live rather than from `e.mods`, deliberately**, so Ctrl can be pressed or released part-way through a drag and take effect immediately. The value-snap bypass half of the convention is moot here — this component does not snap. *(Caught by spot-checking the doc against the code while fixing the gesture bug recorded above, not by anything automated: nothing detects a resolved Open-questions entry that was never struck through.)*
- **No hover feedback signaling the field is draggable — planned, not yet added.** Unlike buttons/menu items, there's no visual change on mouse-enter. Confirmed as a planned addition rather than a deliberate omission.
- **Shares the hardcoded-font-height gap described in `_module.md`.**
- **No settled pattern vs. [`BoxSliderHorizontalComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md) for "drag to change a value" widgets — see `_module.md`.** This component does not wrap `juce::Slider` (the box sliders do, via [`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md)); it derives `BaseInteractiveComponent` and implements only the drag delta itself. Confirmed as an artifact of the two being written at different phases, not a deliberate split — the wrap-`juce::Slider` decision was the developer's, while the "which base does the draggable label use" side never got the same deliberate treatment.

## Reference

`TextLabelDraggableComponent`'s own members (`onClick` and the `final` `mouseDown/Up/Enter/Exit`, plus `hovering`/`pressed`, `currentState()`, `resolveColor()`, are inherited from [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — this class deliberately does **not** override the four mouse handlers):

- `TextLabelDraggableComponent(ConfigKeys::TextLabelDraggableType key, juce::RangedAudioParameter& parameter)` — `parameter` is a live bound reference, always a ctor argument per `conventions.md`, never config data; wires the inherited `onClick` as the gesture-ended hook (`parameter.endChangeGesture()`), **guarded on `dragging` so a click with no drag is a no-op**. An owner must not reassign `onClick`. Also calls `parameter.addListener(this)`, so the display follows external changes.
- `~TextLabelDraggableComponent() override` — calls `parameter.removeListener(this)`. **Required**: the parameter outlives the component, so a surviving registration would be a dangling listener.
- `void parameterValueChanged(int, float) override` *(private)* — repaints so the display follows a change made anywhere but this widget. **Called on whichever thread changed the parameter, including the audio thread**, so it hops to the message thread rather than repainting directly.
- `void parameterGestureChanged(int, bool) override` *(private)* — empty; this component draws no gesture state.
- `void paint(juce::Graphics&) override` — draws background/value-text/outline; value text is `parameter.getText(parameter.getValue(), 0)` plus `parameter.getLabel()` separated by a space, the suffix and its space dropped when the label is empty. Font height from `config.getTextHeight()`, capped by `resolveTextHeight()`.
- `void resized() override` — empty; no internal layout.
- `juce::Component* asEditableComponent()` / `EditableParameter* getEditableParameter()` / `const TempoSource* getEditableTempo() const` — the three answers `ParameterEditable` needs to raise the popup over this field.
- `void mouseDrag(const juce::MouseEvent& e) override` — returns immediately on a right-button drag, which belongs to the popup gesture. Otherwise, on the first drag event begins the change gesture, captures `dragStartValue` and unbinds the mouse; applies `getMouseDownPosition()`-relative `dy * sensitivity`, clamped 0..1, via `setValueNotifyingHost`, repaints. Sensitivity is `config.getSensitivity()`, divided by `Constants::ctrlFineDragRatio` while Ctrl is held — read live each event, so Ctrl takes effect mid-drag.
- `void mouseDoubleClick(const juce::MouseEvent&) override` — resets the parameter to its default value inside a begin/end change gesture, repaints.
- `const TextLabelDraggableConfig& config` *(private)* — resolved style data.
- `juce::RangedAudioParameter& parameter` *(private)* — the live bound parameter.
- `ApvtsEditableParameter editable` *(private)* — owned, wrapping `parameter`, and what this field publishes for typed entry. Its destructor consequence is that `~TextLabelDraggableComponent()` dismisses any open popup **before** deregistering: the popup lives in the [`ParameterEditable`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md) base, which is destroyed after this member, and it holds a reference to it.
- `float dragStartValue = 0.0f` *(private)* — parameter's normalised value at drag start. Only meaningful while `dragging`; the initialiser exists so it is never indeterminate, not because 0 means anything.
- `bool dragging = false` *(private)* — whether a drag is in progress (so the change gesture is begun once, on the first `mouseDrag`).
- `std::optional<juce::MouseInputSource> dragSource` *(private)* — captured for `enableUnboundedMouseMovement`, since the inherited `onClick` has no `MouseEvent` of its own to read `e.source` from.

## Source files

**Documents this file:**
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/ApvtsEditableParameter.h`](src/Core/Parameters/ApvtsEditableParameter.h)
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/BaseInteractiveComponent.cpp`](src/Graphics/Components/BaseInteractiveComponent.cpp)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.cpp`](src/Graphics/Components/BaseInteractiveSliderComponent.cpp)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp)
- [`src/Graphics/Configs/Components/TextLabelDraggableConfig.h`](src/Graphics/Configs/Components/TextLabelDraggableConfig.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)

## Keyboard navigation (2026-10-04)

- A field is an adjustable leaf whose key step runs through the drag's own skew, so a press and two pixels of drag land on one value; Enter raises the parameter popup.
- A screen reader sees a slider named and valued by the parameter, as the popup shows it.


## isModulationArmed (2026-10-04)

The field forwards `isModulationArmed()` to `Modulatable::isArmedForModulation()`, so arrows assign an armed modulator.

Since 2026-10-18 the modulation track draws in the accent at 50 % and its marker in white, matching the knobs (TODO 2026-10-17, later testing).
