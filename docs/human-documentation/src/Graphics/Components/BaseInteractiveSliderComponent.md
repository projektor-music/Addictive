# BaseInteractiveSliderComponent

## Related docs
- Sibling family root: [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) (same *interactive* family; this one derives `juce::Slider` instead of `BaseComponent`). Hierarchy root: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- Descendants: [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md), [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md).
- [`docs/conventions.md`](docs/conventions.md) → "Component family / base-class structure".
- [`docs/glossary.md`](docs/glossary.md) → "Component family".
- [`docs/lessons.md`](docs/lessons.md) → 2026-07-05 entry — the diamond constraint this class *is* the resolution of.
- [`docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) — the shared `getColor()` both interactive families call.

## Role
The interactive-family root for widgets that need real `juce::Slider` API (`onValueChange`, `onDragStart`/`onDragEnd`, `getValue`/`setValue`, `setDoubleClickReturnValue`) rather than plain `juce::Component`. Same hover/press-driven color model as [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md), but on a `juce::Slider` base.

## Design reasoning

**It derives `juce::Slider` and stands *outside* the [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) hierarchy — forced by C++, not chosen.** A class can't cleanly multiple-inherit both a `Component`-rooted base and `juce::Slider`; JUCE doesn't declare `Component` as a virtual base in `Slider`, so combining them yields two ambiguous `Component` subobjects. So this family can't inherit `BaseComponent` alongside `juce::Slider`. It therefore re-declares the `isResizable()` contract locally (pure virtual here) and duplicates a few lines of hover/press bookkeeping, but shares the color-resolution logic that actually matters via `StateColorConfig::getColor()`.

**Sliders wrap `juce::Slider` for a real, developer-owned reason** (2026-07-23 grill): "we needed indeed a lot of the boilerplate of a fully-functional slider already being in the JUCE base class." This is the deliberate half of the "wrap vs. build custom" split — contrast the buttons/menus, which build on bare `Component` on the assistant's recommendation (see `BaseInteractiveComponent.md` / `_module.md`).

**`mouseDown`/`mouseUp` are *not* `final`; `mouseEnter`/`mouseExit` are.** The box sliders still override down/up to add their own drag-start-capture/value-update logic, chaining to this class's implementation first (which itself chains to `juce::Slider`'s) — one more link in a chain they already had. Enter/exit need no such override anywhere today, so they stay `final`.

## History & evolution

**Created in the 2026-07-05 component-manager consolidation, as the named resolution of the diamond constraint (`docs/lessons.md`).** When the interactive family was lifted into `BaseInteractiveComponent`, the box sliders couldn't join it: they need `juce::Slider`'s value/drag machinery, and the diamond above forbids inheriting both. The decision (verified against the pinned JUCE source, not assumed) was to keep this as a standalone `: public juce::Slider` sibling and share the real logic through `StateColorConfig::getColor()` — the origin of the general convention *prefer a shared value-object method over a shared base class when two families can't share one*. [`BaseViewportComponent`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md) was later added for the identical reason against `juce::Viewport`.

**The slope-editing behavior that most stressed the slider design does *not* live here — it wandered four homes before settling on [`HarmonicEditor`](docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditor.md) (2026-07-23 grill, the session's headline "abandoned attempts" find).** Getting the harmonic slope control right in Nov/Dec 2025 was "a nightmare": the interaction is "very unique and relies on a lot of audio background knowledge," and the assisting LLM "had a hard time nailing where in the codebase it should implement the slope feature." It was tried, in order: (1) the parent class, (2) the sliders' `LookAndFeel` (the 2025 `SlopedBoxSliderLookAndFeel` the old-repo issue doc post-mortems), (3) the slider function itself, (4) `HarmonicEditor` owns it — current, and "feels correct because it is behavior local to that component and all the controls are captured in there." The rule that survived: **slope lives in `HarmonicEditor` because it is behavior local to that component, reached by elimination after three worse homes.** The reason the old `LookAndFeel` route was deleted specifically: the de-slope/re-slope conversion belongs in the *component's* logic (`calculateInverseSlopedSliderValue` → `setValueNotifyingHost`), not a draw path — the exact resolution the 2025 post-mortem reached ("untie it from drawing").

**Reuse-tier note for this base (from the same slope discussion, Q8).** The slope feature's three interaction behaviors sort into three homes, and two of them are candidates to live *here* rather than in `HarmonicEditor`: **Ctrl-drag = finer control** is a plugin-wide convention (already in `conventions.md`), and **0.5-snap bypassed under fine control** is a reusable slider-family behavior (the developer expects panning-with-a-bypassable-0.5-snap next), so it belongs at this base level, not as a `HarmonicEditor` one-off. Only **slope-aware reset** (reset target depends on another parameter) is a Unit-level special case for now.

## Open questions / friction with Plugin-vision
- **0.5-snap-bypass isn't yet lifted to this base.** It's currently expressed at the slider/`HarmonicEditor` level; when a second consumer appears (panning), it should become a `BaseInteractiveSliderComponent`-level affordance per the Q8 finding.
- The wrap-`juce::Slider` decision is held provisional-pending-demo like the rest of the component architecture (the go-&-fix-later posture).

## Reference

Every member of `BaseInteractiveSliderComponent`, one line each:

- `BaseInteractiveSliderComponent() = default` / `~BaseInteractiveSliderComponent() override` — trivial ctor; empty dtor.
- `virtual bool isResizable() const = 0` — same contract as `BaseComponent::isResizable()`, re-declared (pure) because this class is outside that hierarchy; each concrete slider derives it from its own config.
- `void mouseDown(const juce::MouseEvent&) override` — chains `juce::Slider::mouseDown`, sets `pressed`, repaints (not `final` — sliders extend it).
- `void mouseUp(const juce::MouseEvent&) override` — chains `juce::Slider::mouseUp`, clears `pressed`, repaints (not `final`).
- `void mouseEnter(...) final` / `mouseExit(...) final` — chain the `juce::Slider` version, set/clear `hovering`, repaint.
- `std::optional<StateColorConfig::State> currentState() const` *(protected)* — pressed→`Select`, hovering→`Hover`, else `std::nullopt`.
- `juce::Colour resolveColor(ConfigKeys::StateColorType key) const` *(protected)* — `ConfigFactory::getStateColorConfig(key).getColor(currentState())`.
- `bool hovering = false` / `bool pressed = false` *(private)* — interaction state (duplicated from the sibling family by necessity, not sloppiness).
- *(private)* `JUCE_DECLARE_NON_COPYABLE(BaseInteractiveSliderComponent)`.

## Source files

**Documents this file:**
- [`src/Graphics/Components/BaseInteractiveSliderComponent.h`](src/Graphics/Components/BaseInteractiveSliderComponent.h)
- [`src/Graphics/Components/BaseInteractiveSliderComponent.cpp`](src/Graphics/Components/BaseInteractiveSliderComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/BaseInteractiveComponent.cpp`](src/Graphics/Components/BaseInteractiveComponent.cpp)
- [`src/Graphics/Components/BaseViewportComponent.h`](src/Graphics/Components/BaseViewportComponent.h)
- [`src/Graphics/Components/BaseViewportComponent.cpp`](src/Graphics/Components/BaseViewportComponent.cpp)
- [`src/Generators/OvertoneGenerator/Units/HarmonicEditor.h`](src/Generators/OvertoneGenerator/Units/HarmonicEditor.h)
- [`src/Generators/OvertoneGenerator/Units/HarmonicEditor.cpp`](src/Generators/OvertoneGenerator/Units/HarmonicEditor.cpp)
