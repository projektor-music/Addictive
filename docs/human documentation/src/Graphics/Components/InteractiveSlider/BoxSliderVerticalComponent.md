# BoxSliderVerticalComponent

## Related docs
- **Source**: [`src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h`](../../../../../../src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h) / [`.cpp`](../../../../../../src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.cpp).
- [`BoxSliderHorizontalComponent.md`](BoxSliderHorizontalComponent.md) — the sibling this mirrors almost field-for-field; read that doc first for the shared reasoning (juce::Slider-based drag with live Ctrl-modifier reads, `modulatable`/`reverseValue` as deliberate groundwork). This doc only covers what's different.
- [`_module.md`](../_module.md) — the "duplicated code may diverge, interfaces should stay in sync" principle this pair is the reference example for.
- [`../../Configs/Components/BoxSliderVerticalConfig.md`](../../Configs/Components/BoxSliderVerticalConfig.md) — the config this component styles from.

## Role
A vertical box slider — the vertical counterpart to `BoxSliderHorizontalComponent`, always representing a normalized 0..1 quantity.

## Design reasoning

**Hardcodes `setRange(0.0, 1.0, ...)` in its own constructor, unlike the horizontal sibling which leaves range to the caller.** This is accepted as correct for now: every vertical box slider built so far represents an already-normalized quantity, so there's been no need for the caller-supplied range `BoxSliderHorizontalComponent` has (its header comment notes horizontal sliders vary — zoom, slope, etc. — vertical ones haven't hit that need yet). **Flagged, not fixed**: if a future vertical slider needs a non-normalized range, this hardcoding needs to open up the same way horizontal's already has. See `_module.md`'s note on this pair: the priority is keeping the two components' *interfaces* aligned as siblings even while a specific behavior like this one differs for a legitimate current reason.

Everything else — Ctrl-for-finer-control implementation, unread `modulatable`/`reverseValue` groundwork, single-state colors, `juce::Slider` base — is identical in reasoning to `BoxSliderHorizontalComponent`; see that doc.

## Reference

Every member of `BoxSliderVerticalComponent`, one line each (identical shape to `BoxSliderHorizontalComponent`, see that doc for the shared reasoning):

- `explicit BoxSliderVerticalComponent(ConfigKeys::BoxSliderVerticalType key)` — resolves `BoxSliderVerticalConfig`; sets `LinearVertical` style, no text box, fixed `setRange(0.0, 1.0, 0.0000001)`, `setSkewFactor(1.0)`, disables JUCE's velocity-based drag.
- `~BoxSliderVerticalComponent() override` — empty; default member teardown.
- `void mouseDown(const juce::MouseEvent& e) override` — calls `juce::Slider::mouseDown` then captures `lastDragPos`/`dragProportion`.
- `void mouseDrag(const juce::MouseEvent& e) override` — same accumulated-proportion approach as the horizontal sibling, but `delta = lastDragPos.y - e.position.y` (dragging up increases the value).
- `void paint(juce::Graphics&) override` — draws background/outline/value-bar fill; bar fills from the bottom (`removeFromBottom`) rather than horizontal's fill-from-left.
- `const BoxSliderVerticalConfig& config` *(private)* — resolved style/behaviour data.
- `juce::Point<float> lastDragPos` *(private)* — previous mouse position, for incremental drag deltas.
- `double dragProportion` *(private)* — accumulated 0..1 position, unsnapped.
