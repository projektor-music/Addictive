# BoxSliderHorizontalComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) — the family base this derives from (`: public juce::Slider`, standing outside the `BaseComponent` hierarchy by the diamond constraint); `hovering`/`pressed`, `currentState()`, and `resolveColor()` are inherited from there.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the "no settled drag-widget pattern" open question this component is one half of (the other half is `TextLabelDraggableComponent`).
- [`docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md) — the sibling "drag to change a value" widget that takes the opposite implementation approach (manual reimplementation instead of building on `juce::Slider`); also the one **missing** the Ctrl-for-finer-control behavior this component implements correctly — worth using this file as the reference when fixing that gap there.
- [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md) — the vertical sibling this mirrors almost field-for-field.
- [`docs/human-documentation/src/Graphics/Configs/Components/BoxSliderHorizontalConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderHorizontalConfig.md) — the config this component styles from.
- [`docs/conventions.md`](docs/conventions.md) → "Modifier keys — consistent meaning across every control" and "Per-axis fixed size" — this component is a correct, working example of both conventions.

## Role
A horizontal box slider — a `juce::Slider` styled as a filled box rather than JUCE's default track/thumb — with drag sensitivity and Ctrl-for-fine-adjustment built in; the caller supplies the value range since horizontal sliders vary in what they represent (zoom, slope, etc.).

## Design reasoning

**Built on `juce::Slider` rather than reimplemented from scratch — the opposite choice from [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md), and not a deliberate split.** This component overrides `mouseDown`/`mouseDrag` only enough to read `e.mods.isCtrlDown()` live on every drag event (JUCE's own velocity-based mode reads modifiers differently, and doesn't fit the "live toggle mid-drag" requirement), while still delegating value range and normalization to `juce::Slider` itself. `TextLabelDraggableComponent` instead reimplements the whole gesture manually. **The developer confirmed the split was unintentional**: the two were written at different phases with no shared decision about which approach "drag to edit a value" widgets should take — not a considered choice based on what each widget needed. See `_module.md`.

**Correctly implements the project's Ctrl-for-finer-control convention.** `mouseDrag()` reads `e.mods.isCtrlDown()` fresh on every event and scales `config.getDragSensitivity()` by 4x when held, accumulating in unsnapped 0..1 proportion space (`dragProportion`) specifically so toggling Ctrl mid-drag changes speed seamlessly without a value jump. This is a correct, working reference implementation of the convention documented in `conventions.md` — `TextLabelDraggableComponent` is missing this entirely (see that file's Open questions).

**`modulatable` and `reverseValue` are unread groundwork, same pattern as the per-axis fixed-size fields.** Neither field is consumed by `paint()` today (the value bar always fills left-to-right, no modulation affordance is drawn) — confirmed as deliberate groundwork ahead of the future modulation-display and reversed/bipolar-slider use cases, not an oversight.

**It paints into `getBorderBounds()`, and it is the first widget outside the `BaseComponent` hierarchy to do so** (2026-08-20). `paint()` previously used `fillAll()` and `getLocalBounds()`, which is indistinguishable from the box model *until* a margin exists and then paints straight over it. Now that [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) gives this family the box model, and `ControlBoxSliderHorizontal_Margin` authors a real 2px band, the fill and the outline both go to the border box instead.

**The value fill's proportion is taken against the box being filled, not `getWidth()`.** This was wrong before the margin existed too — the two differ by twice the outline width — but harmlessly, by one pixel at a 1px outline. A margin makes it matter: `getWidth()` includes the margin, so the fill would have run past the value it represents. Fixing it is the reason this widget's screenshot moved by 0.61% *before* any margin was authored, which was measured separately on purpose so the margin's own 28% could be attributed cleanly.

## History & evolution

**A survivor of the old repo's real widgets** — `BoxSlider` (with its own `LookAndFeel`s) was one of the handful of `Graphics/` classes that ever had a real consumer in `projektor-music/Addictive`, unlike the never-built shape-primitive taxonomy around it (see [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md)). The current file is stamped `28 Jun 2026`; it was later split by direction into horizontal/vertical components under the single-functionality granularity principle (see `_module.md`).

**The slope feature that once lived in a `SlopedBoxSliderLookAndFeel` is gone from the slider entirely — it now lives in [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md).** In 2025 the harmonic-slope behavior was attempted in the sliders' `LookAndFeel` (the second of four homes it tried); that `LookAndFeel` was deleted because the de-slope/re-slope conversion belongs in the *component's* logic, not a draw path (the 2025 post-mortem's own conclusion). See [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) for the full four-home arc — the box slider is the plain, range-agnostic control that remained once slope moved out of it.

**Gained the [`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) base in the 2026-07-05 consolidation.** That base was created specifically because the sliders need real `juce::Slider` API and so can't join the plain-`Component` interactive family (the diamond constraint). This class shed its own hover/press bookkeeping + `resolveColor()` to the base; it keeps `mouseDown`/`mouseDrag` overrides (the base leaves those non-`final`) for its own relative-drag logic, and re-declares `isResizable()` locally since it's outside the [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) hierarchy.

## Reference

`BoxSliderHorizontalComponent`'s own members (`hovering`/`pressed`, `currentState()`, `resolveColor()`, and the `final` `mouseEnter/Exit` are inherited from [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md)):

- `explicit BoxSliderHorizontalComponent(ConfigKeys::BoxSliderHorizontalType key)` — resolves [`BoxSliderHorizontalConfig`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderHorizontalConfig.md); sets `LinearHorizontal` style, no text box, and disables JUCE's built-in velocity-based drag so the component can drive dragging itself.
- `bool isResizable() const override` *(inline)* — duplicated derivation (`!config.getFixedWidth().has_value() && !config.getFixedHeight().has_value()`), not forwarded, since this class is outside the `BaseComponent` hierarchy.
- `void mouseDown(const juce::MouseEvent& e) override` — chains `BaseInteractiveSliderComponent::mouseDown` (which chains to `juce::Slider::mouseDown`, firing `onDragStart`), then captures `lastDragPos`/`dragProportion` for the incremental drag.
- `void mouseDrag(const juce::MouseEvent& e) override` — scales the mouse delta by `config.getDragSensitivity()` (×4 under Ctrl, read live), accumulates in proportion space, clamps 0..1, calls `setValue()` + `repaint()`.
- `void paint(juce::Graphics&) override` — draws background/outline/value-bar fill via the inherited `resolveColor()`, resolved fresh each call.
- `const BoxSliderHorizontalConfig& config` *(private)* — resolved style/behaviour data.
- `juce::Point<float> lastDragPos` *(private)* — previous mouse position, for incremental drag deltas.
- `double dragProportion` *(private)* — accumulated 0..1 position, unsnapped, so snapping never stalls fine drags.
- `isModulatable()` / `isReverseValue()` (on `config`, not this class) — groundwork, not yet consumed (see Design reasoning).

## Source files

**Documents this file:**
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.cpp`](src/Graphics/Components/BaseInteractiveSliderComponent.cpp)
- [`src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h`](src/Graphics/Configs/Components/BoxSliderHorizontalConfig.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)

## Keyboard navigation (2026-10-04)

- Arrows adjust the bar through onDragStart and onDragEnd, exactly as a drag does; a whole-interval range such as the zoom slider moves one interval per press.
