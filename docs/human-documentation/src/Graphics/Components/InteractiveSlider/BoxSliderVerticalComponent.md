# BoxSliderVerticalComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) — the family base both sliders derive from; `hovering`/`pressed`, `currentState()`, and `resolveColor()` are inherited from there.
- [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md) — the sibling this mirrors almost field-for-field; read that doc first for the shared reasoning (juce::Slider-based drag with live Ctrl-modifier reads, `modulatable`/`reverseValue` as deliberate groundwork, the base-class migration, and the History). This doc only covers what's different.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the "duplicated code may diverge, interfaces should stay in sync" principle this pair is the reference example for.
- [`docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md) — the config this component styles from.

## Role
A vertical box slider — the vertical counterpart to [`BoxSliderHorizontalComponent`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md), always representing a normalized 0..1 quantity.

## Design reasoning

**Hardcodes `setRange(0.0, 1.0, ...)` in its own constructor, unlike the horizontal sibling which leaves range to the caller.** This is accepted as correct for now: every vertical box slider built so far represents an already-normalized quantity, so there's been no need for the caller-supplied range `BoxSliderHorizontalComponent` has (its header comment notes horizontal sliders vary — zoom, slope, etc. — vertical ones haven't hit that need yet). **Flagged, not fixed**: if a future vertical slider needs a non-normalized range, this hardcoding needs to open up the same way horizontal's already has. See `_module.md`'s note on this pair: the priority is keeping the two components' *interfaces* aligned as siblings even while a specific behavior like this one differs for a legitimate current reason.

Everything else — Ctrl-for-finer-control implementation, unread `modulatable`/`reverseValue` groundwork, single-state colors, the [`BaseInteractiveSliderComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md) base — is identical in reasoning to `BoxSliderHorizontalComponent`; see that doc.

**It gained an entry-only parameter pointer on 2026-08-25, and what that pointer is *not* is the contract.** Right-click raises [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md) over the bar, through [`docs/human-documentation/src/Graphics/Components/ParameterEditable.md`](docs/human-documentation/src/Graphics/Components/ParameterEditable.md). The popup reads and writes it directly. **On 2026-08-28 that pointer became an [`EditableParameter`](docs/human-documentation/src/Core/Parameters/EditableParameter.md)** rather than a `juce::RangedAudioParameter`, which changes nothing about the contract and is what will let the bars keep typed entry once their values leave the APVTS. It stays **borrowed, not owned**: the bank that wires a bar owns the editable and must keep it alive at least as long as the bar, because the popup a bar raises is destroyed with the bar and deregisters from the editable on its way out. The **drag** path does not, and must not: it belongs to whatever owns the slider, because an owner may transform between the value on screen and the value in the parameter. [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) does exactly that.

**So the class deliberately offers nothing beyond a setter and the contract's getter** — no convenience that reads or writes a value through the pointer, and no listener registration on it. The owner already subscribes, and a second subscription would fight the transform rather than duplicate it harmlessly. This class's doc already warned that "a half-wired binding will appear to work until the host or a preset moves the parameter"; this adds a second way to half-wire it, which is why the constraint sits in the header as a contract rather than in a comment in a body.

**It stays inert for a bar with no parameter published**, which is the normal state for a `BoxSliderVerticalComponent` used anywhere outside the harmonic bank: no popup, no crash, no behaviour change.

**`mouseDown` returns early on a right-click** rather than chaining, because chaining reaches `juce::Slider::mouseDown`, which fires `onDragStart` and opens a host change gesture that no `mouseUp` would close. `mouseDrag` refuses a right-button drag for a related reason: `mouseDown` returned early, so `lastDragPos` and `dragProportion` were never seeded and a delta would be measured against whatever the previous drag left behind.

## History & evolution

**Shares the box slider's history** — a survivor of the old repo's real widgets, split by direction into horizontal/vertical under the granularity principle, and migrated onto `BaseInteractiveSliderComponent` in the 2026-07-05 consolidation (the diamond-forced sibling base). See [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md)'s History for the full arc, including the slope feature leaving the slider `LookAndFeel` for [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md). The one vertical-specific point is the hardcoded `0..1` range (Design reasoning above), a currently-correct asymmetry the pair's interfaces are meant to keep reconcilable.

## Reference

`BoxSliderVerticalComponent`'s own members (interaction/color members inherited from [`docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveSliderComponent.md); identical shape to `BoxSliderHorizontalComponent`, see that doc):

- `explicit BoxSliderVerticalComponent(ConfigKeys::BoxSliderVerticalType key)` — resolves [`BoxSliderVerticalConfig`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md); sets `LinearVertical` style, no text box, fixed `setRange(0.0, 1.0, 0.0000001)`, `setSkewFactor(1.0)`, disables JUCE's velocity-based drag.
- `bool isResizable() const override` *(inline)* — duplicated derivation from `config`'s two per-axis optionals, same as the horizontal sibling (outside the [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) hierarchy).
- `void mouseDown(const juce::MouseEvent& e) override` — chains `BaseInteractiveSliderComponent::mouseDown` (which chains to `juce::Slider::mouseDown`), then captures `lastDragPos`/`dragProportion`.
- `void mouseDrag(const juce::MouseEvent& e) override` — same accumulated-proportion approach as the horizontal sibling, but `delta = lastDragPos.y - e.position.y` (dragging up increases the value).
- `void paint(juce::Graphics&) override` — draws background/outline/value-bar fill via the inherited `resolveColor()`; bar fills from the bottom (`removeFromBottom`) rather than horizontal's fill-from-left.
- `const BoxSliderVerticalConfig& config` *(private)* — resolved style/behaviour data.
- `juce::Point<float> lastDragPos` *(private)* — previous mouse position, for incremental drag deltas.
- `double dragProportion` *(private)* — accumulated 0..1 position, unsnapped.

## Source files

**Documents this file:**
- [`src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.cpp`](src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EditableParameter.h`](src/Core/Parameters/EditableParameter.h)
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.cpp`](src/Graphics/Components/BaseInteractiveSliderComponent.cpp)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h)
- [`src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp`](src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.cpp)
- [`src/Graphics/Configs/Components/BoxSliderVerticalConfig.h`](src/Graphics/Configs/Components/BoxSliderVerticalConfig.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)

## Keyboard navigation (2026-10-04)

- Arrows adjust the bar through onDragStart and onDragEnd, exactly as a drag does, and Enter raises the parameter popup.
- A screen reader sees a slider over the bound parameter, and JUCE's own slider handler while none is bound.
