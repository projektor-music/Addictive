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

**It derives `juce::Slider` and stands *outside* the [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) hierarchy — forced by C++, not chosen.** A class can't cleanly multiple-inherit both a `Component`-rooted base and `juce::Slider`; JUCE doesn't declare `Component` as a virtual base in `Slider`, so combining them yields two ambiguous `Component` subobjects. So this family can't inherit `BaseComponent` alongside `juce::Slider`. It therefore duplicates a few lines of hover/press bookkeeping, but shares the color-resolution logic that actually matters via `StateColorConfig::getColor()`. **The layout contract is no longer among what has to be duplicated** (2026-08-20): [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) carries it without deriving `juce::Component`, so it fits under `juce::Slider` and this class inherits the same definition `BaseComponent` does.

**Sliders wrap `juce::Slider` for a real, developer-owned reason** (2026-07-23 grill): "we needed indeed a lot of the boilerplate of a fully-functional slider already being in the JUCE base class." This is the deliberate half of the "wrap vs. build custom" split — contrast the buttons/menus, which build on bare `Component` on the assistant's recommendation (see `BaseInteractiveComponent.md` / `_module.md`).

**`mouseDown`/`mouseUp` are *not* `final`; `mouseEnter`/`mouseExit` are.** The box sliders still override down/up to add their own drag-start-capture/value-update logic, chaining to this class's implementation first (which itself chains to `juce::Slider`'s) — one more link in a chain they already had. Enter/exit need no such override anywhere today, so they stay `final`.

## History & evolution

**Joined the shared layout contract, 2026-08-20.** The re-declared pure virtual `isResizable()` was removed and the two concrete box sliders now forward `getFixedWidth()`/`getFixedHeight()` from their configs instead, with `isResizable()` derived from those by `LayoutParticipant`. The header comment instructing that the duplicated expression "be kept identical" to `BaseComponent`'s is gone with it — there is now one definition and nothing to keep in step. See [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) for why the re-declaration was dead API rather than useful symmetry.

**Created in the 2026-07-05 component-manager consolidation, as the named resolution of the diamond constraint (`docs/lessons.md`).** When the interactive family was lifted into `BaseInteractiveComponent`, the box sliders couldn't join it: they need `juce::Slider`'s value/drag machinery, and the diamond above forbids inheriting both. The decision (verified against the pinned JUCE source, not assumed) was to keep this as a standalone `: public juce::Slider` sibling and share the real logic through `StateColorConfig::getColor()` — the origin of the general convention *prefer a shared value-object method over a shared base class when two families can't share one*. [`BaseViewportComponent`](docs/human-documentation/src/Graphics/Components/BaseViewportComponent.md) was later added for the identical reason against `juce::Viewport`.

**The slope-editing behaviour that most stressed the slider design does *not* live here**, and the reason matters for this class. It wandered four homes before settling on [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) — two of them inside this family, the sliders' `LookAndFeel` and the slider function itself. The full arc is in that file's History; what it settled is that a de-slope/re-slope conversion belongs in a **component's own logic**, never in a draw path. That is why no slider in this family carries a value transform, and why the deleted `SlopedBoxSliderLookAndFeel` is not coming back.

**Reuse-tier note for this base (from the same slope discussion, Q8).** The slope feature's three interaction behaviors sort into three homes, and two of them are candidates to live *here* rather than in `HarmonicEditor`: **Ctrl-drag = finer control** is a plugin-wide convention (already in `conventions.md`), and **0.5-snap bypassed under fine control** is a reusable slider-family behavior (the developer expects panning-with-a-bypassable-0.5-snap next), so it belongs at this base level, not as a `HarmonicEditor` one-off. Only **slope-aware reset** (reset target depends on another parameter) is a Unit-level special case for now.

## Open questions / friction with Plugin-vision
- **0.5-snap-bypass isn't yet lifted to this base.** It's currently expressed at the slider/`HarmonicEditor` level; when a second consumer appears (panning), it should become a `BaseInteractiveSliderComponent`-level affordance per the Q8 finding.
- The wrap-`juce::Slider` decision is held provisional-pending-demo like the rest of the component architecture (the go-&-fix-later posture).

## Reference

Every member of `BaseInteractiveSliderComponent`, one line each:

- `BaseInteractiveSliderComponent() = default` / `~BaseInteractiveSliderComponent() override` — trivial ctor; empty dtor. **Deliberately kept while the 17 leaf classes lost theirs (2026-08-08):** an out-of-line destructor definition anchors the vtable to one translation unit instead of emitting it in every one, which is a property only a polymorphic base has. See `docs/conventions.md` → "Empty destructors".
- `juce::Component& asComponent()` / `const juce::Component& asComponent() const` *(override)* — both `return *this;`; the only thing [`LayoutParticipant`](docs/human-documentation/src/Graphics/Components/LayoutParticipant.md) requires of an implementer.
- *(removed 2026-08-20)* `virtual bool isResizable() const = 0` — was re-declared pure here because this class sits outside `BaseComponent`'s hierarchy, with each concrete slider hand-copying the same expression. It was dead API — implemented by two concrete sliders and called by nothing — and is now inherited from `LayoutParticipant`, derived and non-virtual, alongside the per-axis getters the sliders forward instead.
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
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)

## Keyboard navigation (2026-10-04)

- Every slider is an adjustable navigation leaf that declines every key, so juce::Slider's own arrow handling never runs and navigation keys reach the editor.
