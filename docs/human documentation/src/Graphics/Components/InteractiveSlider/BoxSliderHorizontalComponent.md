# BoxSliderHorizontalComponent

## Related docs
- **Source**: [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h`](../../../../../../src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h) / [`.cpp`](../../../../../../src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp).
- [`_module.md`](../_module.md) — the "no settled drag-widget pattern" open question this component is one half of (the other half is `TextLabelDraggableComponent`).
- [`TextLabelDraggableComponent.md`](../Interactive/TextLabelDraggableComponent.md) — the sibling "drag to change a value" widget that takes the opposite implementation approach (manual reimplementation instead of building on `juce::Slider`); also the one **missing** the Ctrl-for-finer-control behavior this component implements correctly — worth using this file as the reference when fixing that gap there.
- [`BoxSliderVerticalComponent.md`](BoxSliderVerticalComponent.md) — the vertical sibling this mirrors almost field-for-field.
- [`../../Configs/Components/BoxSliderHorizontalConfig.md`](../../Configs/Components/BoxSliderHorizontalConfig.md) — the config this component styles from.
- [`docs/conventions.md`](../../../../../conventions.md) → "Modifier keys — consistent meaning across every control" and "Per-axis fixed size" — this component is a correct, working example of both conventions.

## Role
A horizontal box slider — a `juce::Slider` styled as a filled box rather than JUCE's default track/thumb — with drag sensitivity and Ctrl-for-fine-adjustment built in; the caller supplies the value range since horizontal sliders vary in what they represent (zoom, slope, etc.).

## Design reasoning

**Built on `juce::Slider` rather than reimplemented from scratch — the opposite choice from `TextLabelDraggableComponent`, and not a deliberate split.** This component overrides `mouseDown`/`mouseDrag` only enough to read `e.mods.isCtrlDown()` live on every drag event (JUCE's own velocity-based mode reads modifiers differently, and doesn't fit the "live toggle mid-drag" requirement), while still delegating value range and normalization to `juce::Slider` itself. `TextLabelDraggableComponent` instead reimplements the whole gesture manually. Confirmed during this documentation session: these were written at different phases with no shared decision made about which approach "drag to edit a value" widgets should take — not a considered choice based on what each widget specifically needed. See `_module.md`.

**Correctly implements the project's Ctrl-for-finer-control convention.** `mouseDrag()` reads `e.mods.isCtrlDown()` fresh on every event and scales `config.getDragSensitivity()` by 4x when held, accumulating in unsnapped 0..1 proportion space (`dragProportion`) specifically so toggling Ctrl mid-drag changes speed seamlessly without a value jump. This is a correct, working reference implementation of the convention documented in `conventions.md` — `TextLabelDraggableComponent` is missing this entirely (see that file's Open questions).

**`modulatable` and `reverseValue` are unread groundwork, same pattern as the per-axis fixed-size fields.** Neither field is consumed by `paint()` today (the value bar always fills left-to-right, no modulation affordance is drawn) — confirmed as deliberate groundwork ahead of the future modulation-display and reversed/bipolar-slider use cases, not an oversight.

## Reference

Every member of `BoxSliderHorizontalComponent`, one line each:

- `explicit BoxSliderHorizontalComponent(ConfigKeys::BoxSliderHorizontalType key)` — resolves `BoxSliderHorizontalConfig`; sets `LinearHorizontal` style, no text box, and disables JUCE's built-in velocity-based drag so the component can drive dragging itself.
- `~BoxSliderHorizontalComponent() override` — empty; default member teardown.
- `void mouseDown(const juce::MouseEvent& e) override` — calls `juce::Slider::mouseDown` then captures `lastDragPos`/`dragProportion` for the incremental drag.
- `void mouseDrag(const juce::MouseEvent& e) override` — scales the mouse delta by `config.getDragSensitivity()` (×4 under Ctrl), accumulates in proportion space, clamps 0..1, calls `setValue()` + `repaint()`.
- `void paint(juce::Graphics&) override` — draws background/outline/value-bar fill, all single-state (`.getBase()`) colours resolved fresh each call.
- `const BoxSliderHorizontalConfig& config` *(private)* — resolved style/behaviour data.
- `juce::Point<float> lastDragPos` *(private)* — previous mouse position, for incremental drag deltas.
- `double dragProportion` *(private)* — accumulated 0..1 position, unsnapped, so snapping never stalls fine drags.
- `isModulatable()` / `isReverseValue()` (on `config`, not this class) — groundwork, not yet consumed (see Design reasoning).
