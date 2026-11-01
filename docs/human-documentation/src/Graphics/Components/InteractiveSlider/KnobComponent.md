# KnobComponent

## Related docs
- Parent module doc: [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md).
- Its own style config: [`docs/human-documentation/src/Graphics/Configs/Components/KnobConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/KnobConfig.md).
- Its two family siblings, which it deliberately diverges from: [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md) and [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md).
- The widget whose parameter-binding pattern it copies: [`docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md).
- The base it derives, and why that base stands outside the `BaseComponent` hierarchy: [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md).
- [`docs/conventions.md`](docs/conventions.md) — "Modifier keys — consistent meaning across every control" (Ctrl for finer control, read live), and the config key/naming rules.

## Role
A rotary control: a dial with a value arc, bound directly to a `juce::RangedAudioParameter`. The plugin's first rotary widget.

## Design reasoning

**It is general infrastructure, not an envelope part.** It was built for the anchor AHDSR's five stage knobs, but every future modulator, effect and mixer strip will want a rotary control, so it lives in the shared `Graphics/Components/` tree rather than in `src/Modulation/` and is written to that standard. Nothing about it knows what an envelope is.

**It binds a parameter directly, and that is a deliberate divergence from its two siblings.** [`BoxSliderVerticalComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md) fixes a `0..1` normalised range on the inherited `juce::Slider` and leaves the owner to wire it to a parameter. This class instead takes a `juce::RangedAudioParameter&` and owns the whole binding: the normalised conversion, the host `beginChangeGesture`/`endChangeGesture` calls, and the listener that follows external changes.

- **Why diverge rather than match the family.** The box sliders predate the pattern; they are not a considered choice to copy. Five knobs on the AHDSR card alone would each need hand-wiring in both directions, and [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md)'s header already records what hand-wiring costs — a half-wired binding *appears to work* until the host or a preset moves the parameter, at which point the widget silently stops agreeing with it.
- **This is not a retrofit mandate.** Converting the box sliders to match was explicitly out of scope. The divergence is recorded in [`docs/conventions.md`](docs/conventions.md) so a future reader meets a stated reason rather than an unexplained inconsistency.

**It inherits `juce::Slider` for the family's hover/press tracking and the layout contract, not for its value model — and the inherited value is deliberately inert.** This is the subtlest thing about the class. Deriving [`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) means inheriting a `juce::Slider`, which carries a value of its own. Keeping that value synchronised with the parameter would mean two copies of one number that could disagree, which is the exact failure the parameter binding exists to prevent. So the inherited value is never read and never written: `paint()` reads the parameter every time, and `mouseDrag()` deliberately does **not** chain to `juce::Slider::mouseDrag`, since that call is the only thing that would move it.

The alternative — deriving `BaseComponent` instead, like `TextLabelDraggableComponent` does, and avoiding the dead value entirely — was not taken, because family placement is what makes the rotary control findable next to the other sliders, and because `BaseInteractiveSliderComponent` exists precisely to host Slider-rooted widgets. The dead value is the price of that placement, and it is documented rather than hidden.

**A click that never moves is a no-op.** The change gesture opens lazily on the first `mouseDrag`, not on `mouseDown`, so a press with no movement reports nothing to the host. `mouseUp` guards on the same `dragging` flag, because ending a gesture that was never begun is something JUCE asserts on in debug builds. Same shape as `TextLabelDraggableComponent`, and for the same reason.

**Displacement is measured from the mouse-down point, not accumulated per event.** That makes a drag idempotent in position: returning the pointer to where it started returns the value there too. The box sliders instead accumulate a delta per event into an unsnapped running proportion — a different approach, needed there because their inherited value *is* the source of truth and would otherwise snap away a fine drag before it accumulated.

**Ctrl is read live, via `ModifierKeys::getCurrentModifiersRealtime()`**, so it engages and disengages mid-gesture. Note that the two box sliders read `e.mods` instead, which is the event's snapshot — so the family is not internally consistent on this, and `conventions.md` named the two the wrong way round until 2026-08-23.

**Geometry is derived from a single diameter so nothing can overlap.** The dial squares itself off the shorter side of `getContentBounds()` and centres, so a knob handed a non-square slot stays round. The arc's centre-line sits half a stroke inside the outer edge, and the dial stops a stroke short of the arc — each radius derived from the one outside it rather than authored separately.

**The value arc is skipped, not stroked, when it has zero length.** A zero-length path with a rounded cap still paints a dot, which would show a filled arc at a value that has none.

**It became a popup-raising surface on 2026-08-25.** Right-click opens [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md) over it, through [`docs/human-documentation/src/Graphics/Components/ParameterEditable.md`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md) -- the contract carries the gesture and the popup's lifetime, so this class contributes three getters and one early return. Two details are load-bearing rather than incidental:

- **The popup check runs first and returns early**, so a right-click never reaches the drag bookkeeping and never opens a host change gesture there is no matching end for.
- **`mouseDrag` refuses a right-button drag too.** JUCE applies no drag threshold, so a single unnoticed pixel of movement while right-clicking would otherwise move the value as well as opening the popup over it.

**Its constructor gained a nullable `const TempoSource*`, defaulted.** Only an owner whose parameter can take a typed note value has to supply one; the rest pass nothing, and note values then resolve against the fallback -- which they would refuse anyway on a unit that is not a duration.

**It no longer overrides the depth-drag distance (2026-09-22).** The knob used to answer the
modulation mixin with its own `dragSensitivity`, which is already pixels per full range; the depth
gesture is now one authored distance on every control, so a knob and a wide-range value field assign
at the same speed.

## History & evolution

**Created 2026-08-23** as the third chapter of the anchor-AHDSR work, and the first rotary control in the plugin — `Graphics/Components/InteractiveSlider/` held only the two box sliders before it.

**Its angles, size and sensitivity are a first draft, not settled values.** A 270-degree sweep from `1.2*pi` to `2.8*pi` (seven o'clock round to five o'clock), 44 px square, sensitivity 150. The sweep leaves a gap at the bottom deliberately: a full circle leaves minimum and maximum touching, so a knob at 0 and a knob at 1 read the same at a glance. All of these are meant to be reacted to at the interface-approval gate rather than defended.

## Open questions / friction with Plugin-vision

- **The mouse wheel does nothing.** `juce::Slider`'s inherited wheel handling moves its own value, which nothing here reads, so scrolling a knob is silently a no-op. The box sliders *do* respond to the wheel, because their inherited value is real. This is an inconsistency rather than a settled decision — it was outside the chapter's stated interaction list, which covers drag, Ctrl, double-click and the click-is-a-no-op rule.
- **`modulatable` is carried but unread.** The config declares it for consistency with the box sliders. Nothing consumes it until the modulation-assignment system exists.
- **The parameter-bound widget pattern is now two classes and not a base.** `TextLabelDraggableComponent` and this class each implement the same binding by hand — listener registration, lazy gesture, live Ctrl, mouse unbinding — across two different inheritance branches. A third one would be the point at which the duplication should become shared code, but the two branches are exactly the diamond `BaseInteractiveSliderComponent` exists to work around, so the shared piece would have to be a mixin rather than a base.

## Reference

- `KnobComponent(ConfigKeys::KnobType, juce::RangedAudioParameter&)` — resolves the config, configures the inherited Slider's cosmetic state, builds its `ApvtsEditableParameter` over the parameter, registers as a parameter listener.
- `~KnobComponent()` — dismisses any open popup first, then deregisters from the parameter. The dismissal is not tidiness: the popup lives in the [`ParameterEditable`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md) base, a base is destroyed after the derived class's members, and the popup holds a reference to `editable`.
- `std::optional<int> getFixedWidth() / getFixedHeight() const override` — pure forwards of the config's per-axis optionals.
- `std::optional<ConfigKeys::EdgeType> getMarginKey() / getPaddingKey() const override` — pure forwards.
- `void mouseDown(const juce::MouseEvent&) override` — calls `handleParameterPopupClick(e)` first and returns early on a right-click; otherwise chains to the base for press tracking. Opens no gesture either way.
- `juce::Component* asEditableComponent()` / `EditableParameter* getEditableParameter()` / `const TempoSource* getEditableTempo() const` — the three answers `ParameterEditable` needs to raise the popup over this knob.
- `void mouseUp(const juce::MouseEvent&) override` — chains to the base, then ends the gesture and re-binds the mouse, guarded on `dragging`.
- `void mouseDrag(const juce::MouseEvent&) override` — opens the gesture and unbinds the mouse on its first call; applies mouse-down-relative `dy / sensitivity`, clamped `0..1`, via `setValueNotifyingHost`. Does not chain to `juce::Slider`.
- `void mouseDoubleClick(const juce::MouseEvent&) override` — resets to the parameter default as one complete gesture.
- `void paint(juce::Graphics&) override` — dial fill, dial outline, full-sweep track, value arc, pointer line.
- `void parameterValueChanged(int, float) override` *(private)* — hops to the message thread via a `SafePointer` and repaints.
- `void parameterGestureChanged(int, bool) override` *(private)* — empty; nothing here draws gesture state.
- `float angleForProportion(float) const` *(private)* — maps a normalised value onto the track's start/end angles.
- `const KnobConfig& config` *(private)* — held by reference, so a later style edit is tracked rather than snapshotted.
- `juce::RangedAudioParameter& parameter` *(private)* — the single source of truth for this widget's value.
- `ApvtsEditableParameter editable` *(private)* — owned, wrapping `parameter`, and the only thing this widget publishes for typed entry. Owned here because nothing else could own it: the popup needs an [`EditableParameter`](docs/human-documentation/src/Core/Parameters/EditableParameter.md), and this widget is the only thing whose lifetime matches the binding.
- `float dragStartValue` *(private)* — the parameter's normalised value when the current drag began; meaningful only while `dragging`.
- `bool dragging` *(private)* — whether a gesture is open; what keeps the begin/end calls matched.
- `std::optional<juce::MouseInputSource> dragSource` *(private)* — kept so the mouse can be re-bound when the drag ends.
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

## Source files

**Documents this file:**
- [`src/Graphics/Components/InteractiveSlider/KnobComponent.h`](src/Graphics/Components/InteractiveSlider/KnobComponent.h)
- [`src/Graphics/Components/InteractiveSlider/KnobComponent.cpp`](src/Graphics/Components/InteractiveSlider/KnobComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/ApvtsEditableParameter.h`](src/Core/Parameters/ApvtsEditableParameter.h)
- [`src/Graphics/Configs/Components/KnobConfig.h`](src/Graphics/Configs/Components/KnobConfig.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.cpp`](src/Graphics/Components/BaseInteractiveSliderComponent.cpp)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)

## Keyboard navigation (2026-10-04)

- Arrows adjust a knob by two drag pixels of its own sensitivity per press, Shift+arrow moves a modulation depth as a Shift drag does, and Enter raises the parameter popup because a parameter has no click action.
- A screen reader sees a slider named and valued by the parameter, as the popup shows it.


## isModulationArmed (2026-10-04)

The knob forwards `isModulationArmed()` to `Modulatable::isArmedForModulation()`, so arrows assign an armed modulator.

Since 2026-10-18 every knob's value arc is grey, the amp envelope's included, so the accent always means modulation (2026-10-17 question round).

The focused band draws in the accent at 50 % and the live dot in white, stacked over the grey value (TODO 2026-10-17, later testing).

## Domain-state binding (2026-11-01)

The knob binds an `EditableParameter`, so a domain-state lane works as a host parameter does, and its drag code moved to `ParameterDragGesture`, shared with the fader.
