# TextLabelDraggableComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — the interactive-family base this derives from. It does **not** override the base's `final` `mouseDown/Up/Enter/Exit`; the drag lives in `mouseDrag`, and the inherited `onClick` (fired by the base's `mouseUp`) is used as the gesture-ended hook.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the hardcoded-font-height gap listed there covered this file's `.withHeight(18.0f)`; closed 2026-07-26.
- [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md) — the sibling "drag to change a value" widget with the opposite implementation approach and the correct Ctrl-modifier behavior this file is missing.
- [`docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) — the config this component styles from.
- [`docs/conventions.md`](docs/conventions.md) → "Content vs. style — keep config count low" — why the bound `juce::RangedAudioParameter&` is a constructor argument, never config data ("Live `juce` references... can never go in a value config").
- [`docs/conventions.md`](docs/conventions.md) → "Modifier keys — consistent meaning across every control" — the project-wide Ctrl-for-finer-control convention this component doesn't yet implement (see Open questions).

## Role
A vertical-drag text field bound to a `juce::RangedAudioParameter`, displaying its current value and letting the user drag up/down to change it — the field-level building block behind clusters like [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md).

## Design reasoning

**Value-change sensitivity and font height are both config-driven.** `sensitivity` (value change per pixel of vertical drag) lives on [`TextLabelDraggableConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) alongside the other style fields — a deliberate, properly-externalized parameter. Font height used to be the opposite case: `paint()` hardcoded `.withHeight(18.0f)` and the config had no text-height field to move it into. **Closed 2026-07-26** — `textHeight` was added to this config together with the three others sharing the gap, and `paint()` reads it (see `_module.md`).

**Then 2026-08-07 changed what that field *means*: `textHeight` is a maximum, not a fixed size.** Adding the field had externalized the number without fixing the underlying defect — the font was sized from the authored constant alone, derived from neither the box's width nor its height, so this component was only ever correct at the size it happened to be authored against. It was laid out into an 11px row while asking for 18px text, and simply rendered outside its own box. That was the long-standing clipping complaint against the coarse-pitch and frequency-offset fields.

`paint()` now calls [`BaseComponent::resolveTextHeight()`](docs/human-documentation/src/Graphics/Components/BaseComponent.md), which caps the authored value at the **content box's** height. **Height only — width was rejected.** The original ruling asked for both constraints, and fitting to width does guarantee nothing ever overflows; it was dropped once the consequence was concrete. This component's text is a live parameter value, so a width fit would resize it *mid-drag* as the value crossed 9 to 10 or gained a minus sign, and the two fields sharing the general `TuningTextLabelDraggable` config would render at different sizes whenever their values differed in length. A value that jitters in size while being dragged is worse than one that overflows a narrow box.

**`paint()` also moved fully onto the box model in the same pass.** It used `fillAll()`, which floods the margin band and is the one call that silently defeats the model — now `fillRect(getBorderBounds())`. The outline draws on the border box too, and the text into `getContentBounds()`. Note that `drawRect` **contains** its stroke inside the rectangle rather than centring it on the path, so unlike the preset browser's rounded outlines, none of this component's stroke bleeds back into its margin.

**The drag reuses the base's interaction plumbing rather than tracking press state itself.** Because it derives [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) and leaves the base's `final` `mouseDown/Up` in place, the base's own `pressed` flag is already true for exactly the mouse-down-to-up span — i.e. the whole drag — so the inherited `resolveColor()` reflects "actively dragged" as `Select` with no bookkeeping here. The drag delta is computed in `mouseDrag` from `MouseEvent::getMouseDownPosition()` (not a hand-captured start Y), and the inherited `onClick` (fired unconditionally by the base's `mouseUp`) is wired in the constructor as the "gesture ended" hook. Note that the component genuinely resolves state through the base rather than only ever reading `.getBase()` — whether any hover or select role is actually *populated* is a `TextLabelDraggableConfig` decision, separate from whether the component can express one.

## History & evolution

**One of the earliest interactive widgets** — its header is stamped `Created: 11 Jun 2026`, predating this git repo (first commit 2026-06-26) and the config system; it is the field-level draggable value control the additive-synth tuning fields were always built from. `TextLabelStaticComponent` was later split *out of* it (2026-07-01) when the `TuningComponent` redesign needed a read-only descriptor label — a single-functionality granularity split (see [`docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md)).

**Its drag was rebuilt onto the base's interaction model in the 2026-07-05 consolidation (Chapter 4).** Earlier it captured its own `dragStartY` and owned `mouseDown`/`mouseUp` to bracket the parameter change gesture. The rework had it derive `BaseInteractiveComponent`, keep the base's `final` `mouseDown/Up/Enter/Exit` as-is, and move the whole gesture into `mouseDrag` (using `getMouseDownPosition()`) + `mouseDoubleClick`, wiring the inherited `onClick` as the gesture-end hook. A deliberate side effect: the base's `pressed` tracking now spans exactly the drag, so drag-as-`Select` color resolution comes for free (see Design reasoning). Fields changed accordingly — `dragStartY` was dropped; `dragging` and a `dragSource` optional (for `enableUnboundedMouseMovement`, since `onClick` carries no `MouseEvent` to read `e.source` from) were added.

## Open questions / friction with Plugin-vision

- **Ctrl-for-finer-control isn't implemented here, and per `conventions.md` it should be.** `mouseDrag()` computes `dragStartValue + dy * config.getSensitivity()` with no read of `ModifierKeys::getCurrentModifiersRealtime()` and no value-snap bypass — the project's documented modifier-key convention says Ctrl should give finer/higher-resolution dragging (and bypass snapping) "where a control can sensibly support it," and a draggable value field is exactly that case. Confirmed as an unimplemented gap, not a deliberate exception for this component.
- **No hover feedback signaling the field is draggable — planned, not yet added.** Unlike buttons/menu items, there's no visual change on mouse-enter. Confirmed as a planned addition rather than a deliberate omission.
- **Shares the hardcoded-font-height gap described in `_module.md`.**
- **No settled pattern vs. [`BoxSliderHorizontalComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md) for "drag to change a value" widgets — see `_module.md`.** This component does not wrap `juce::Slider` (the box sliders do, via [`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md)); it derives `BaseInteractiveComponent` and implements only the drag delta itself. Confirmed as an artifact of the two being written at different phases, not a deliberate split — the wrap-`juce::Slider` decision was the developer's, while the "which base does the draggable label use" side never got the same deliberate treatment.

## Reference

`TextLabelDraggableComponent`'s own members (`onClick` and the `final` `mouseDown/Up/Enter/Exit`, plus `hovering`/`pressed`, `currentState()`, `resolveColor()`, are inherited from [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — this class deliberately does **not** override the four mouse handlers):

- `TextLabelDraggableComponent(ConfigKeys::TextLabelDraggableType key, juce::RangedAudioParameter& parameter)` — `parameter` is a live bound reference, always a ctor argument per `conventions.md`, never config data; wires the inherited `onClick` as the gesture-ended hook (`parameter.endChangeGesture()`).
- `~TextLabelDraggableComponent() override` — empty; default member teardown.
- `void paint(juce::Graphics&) override` — draws background/value-text/outline; value text uses `parameter.convertFrom0to1()` formatted to `config.getDecimalPlaces()`, font height from `config.getTextHeight()`.
- `void resized() override` — empty; no internal layout.
- `void mouseDrag(const juce::MouseEvent& e) override` — on the first drag event begins the change gesture and captures `dragStartValue`; applies `getMouseDownPosition()`-relative `dy * config.getSensitivity()`, clamped 0..1, via `setValueNotifyingHost`, repaints.
- `void mouseDoubleClick(const juce::MouseEvent&) override` — resets the parameter to its default value inside a begin/end change gesture, repaints.
- `const TextLabelDraggableConfig& config` *(private)* — resolved style data.
- `juce::RangedAudioParameter& parameter` *(private)* — the live bound parameter.
- `float dragStartValue` *(private)* — parameter's normalised value at drag start.
- `bool dragging = false` *(private)* — whether a drag is in progress (so the change gesture is begun once, on the first `mouseDrag`).
- `std::optional<juce::MouseInputSource> dragSource` *(private)* — captured for `enableUnboundedMouseMovement`, since the inherited `onClick` has no `MouseEvent` of its own to read `e.source` from.

## Source files

**Documents this file:**
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)

**Related — source for files this doc refers to:**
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
