# GlobalScaleManager

## Related docs
- Module doc: [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md).
- [`docs/conventions.md`](docs/conventions.md) → the "global downscale step" entry.
- The ladder it snaps to: [`docs/human-documentation/src/Core/Util/Constants.md`](docs/human-documentation/src/Core/Util/Constants.md) (`componentScaleSteps`).
- Its only consumer: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) — `layoutRow()` applies the step.
- The component whose starvation problem drove the whole mechanism: [`docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md).
- [`docs/lessons.md`](docs/lessons.md) — the 2026-07-12 compounding-transform entry.

## Role
Owns a single editor-wide downscale step, recomputed once per editor resize, that every fixed-axis component renders at.

## Design reasoning

**One value, one application point — and that is the entire design.** The step is derived from how far the editor's *overall* size has shrunk relative to the 1300×700 reference: the smaller of the width and height ratios, snapped **down** to the nearest rung of `Constants::componentScaleSteps`, with the ladder floor as the fallback when even that does not fit. Every fixed-axis component then renders at that one number.

**Why a single global value rather than per-component measurement.** This is the point of the class, and it was learned the hard way (see History). A uniform `AffineTransform::scale()` **cascades to children for free** — a JUCE component's transform affects everything painted inside it. So the moment more than one level of the tree computes and applies its own scale, the factors *multiply*. One global value applied at exactly one point per component makes that impossible by construction rather than by discipline.

**Update ordering is a hard requirement.** `updateFromEditorSize()` must run in `AddictiveAudioProcessorEditor::resized()` **before** any child layout, because the cascade of child `resized()` calls that follows reads `getScale()`. This is a temporal coupling that the type system cannot enforce — it is stated in the header and is the class's main hazard.

**Downscale only, deliberately.** The ladder stops at `1.0f`. Auto-*upscaling* under an allotted-space rule would be circular — flexible siblings would shrink in order to feed fixed ones — so a future user-facing zoom feature needs its own separate list of values above 1.0 that this ladder applies on top of, not an extension of this one. See [`docs/human-documentation/src/Core/Util/Constants.md`](docs/human-documentation/src/Core/Util/Constants.md).

**Components with no fixed axis are untouched** regardless of the global scale. They are meant to flex, not to shrink uniformly.

## History & evolution

**Built in two steps during the resizes work.** The scale-step ladder arrived first (`f86ec7a`), and the editor-wide step itself at `2daaa59` (2026-07-12). Both are inventions of this repository — there is no old-repo ancestor.

**It was introduced as a *composition* with a local mechanism, and then replaced it entirely.** This is the class's real history, and it is a five-commit arc worth reading as one unit:

1. Originally, each fixed-axis component checked whether it fit **its own allotted space** (`BaseComponent::selectScaleStep()`) and stepped down locally.
2. That missed a whole class of case: a component could stay at full authored size while the entire editor shrank well below its reference, as long as its own row happened to have slack — which `tuningPanel`'s row always does.
3. `2daaa59` added this class and composed the two: `BaseComponent::effectiveScaleStep()` took **whichever was smaller**, so either constraint could force a smaller rendering.
4. That composition then produced the failure the local mechanism could not avoid. [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) propagated its own local step outward through `getFixedWidth()` so its row siblings could reclaim freed space — and its parent's `layoutRow()` treated that already-shrunk value as an ordinary authored size and applied *its* step on top. **Two ~0.7 steps compound to ~0.5; three to ~0.34.** Observed live at roughly **0.2× against an intended 0.5× floor**.
5. `62b413a` (2026-07-12) **removed the local system outright.** `selectScaleStep()` and `effectiveScaleStep()` were deleted along with `layoutRow()`'s per-child allotted-space computation. Every fixed-axis child now renders at this one editor-wide step, uniformly — and FlexBox's own remainder distribution handles the rest correctly once every fixed sibling agrees on one number.

**So the abandoned approach is "per-component local starvation measurement," and it lost because it was multiplicative in a tree.** The successor is not merely simpler; it removes the bug class rather than fixing an instance of it. The same commit rewrote `BaseComponentLayoutRowTests.cpp` and `TuningPanelComponentTests.cpp` to trigger through this class instead, and repurposed the `TuningComponent_Starved` screenshot baseline — which reproduced **byte-for-byte identical** to the already-approved image, confirming the replacement was behaviour-preserving where it mattered.

**2026-09-10 — the height ratio went, and the method with it.** The step was
`min(editorWidth / 1300, editorHeight / 700)`, so an editor that was wide and short shrank every
control in the plugin. That was the right answer while nothing could scroll; once the tab area became
a vertical viewport it stopped being one, because a window too short for its contents then both
scrolled *and* shrank — two mechanisms answering the same question in two different ways.

`updateFromEditorSize(int, int)` became `updateFromEditorWidth(int)` rather than keeping a parameter
it ignores: an argument that does nothing is a claim the interface makes and the implementation does
not honour, and every call site but one already passed the reference height.

**Why height is not merely deprioritised but absent.** Nothing outside the tab area flexes with the
window's height — the tab row, the separator, the dock and the keyboard strip are all authored pixel
heights — so after the viewport there is nothing left for a height ratio to protect.

## Open questions / friction with Plugin-vision

- **The developer doubts the singleton.** This was an **AI-suggested decision he accepted on trust**, and his current read is that it is "a bit much for 1 value" — it holds editor-lifetime state that [`PluginEditor`](docs/human-documentation/src/PluginEditor.md) could simply own, and unlike [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md)/[`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md) it has no day-one precedent behind it. → A genuine candidate to become editor-owned; see [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md)'s Open questions.
- **The ordering requirement is undefended.** Nothing prevents a future component from reading `getScale()` during a layout pass that ran before `updateFromEditorSize()`; the result would be a silently stale scale for one frame.
- **A user-facing global zoom is expected** ([`docs/plugin-vision.md`](docs/plugin-vision.md)) and must not extend this ladder — see the downscale-only note above.

## Reference

- `static GlobalScaleManager& getInstance()` — singleton accessor (function-local static).
- Deleted copy constructor and copy assignment.
- `void updateFromEditorSize(int editorWidth, int editorHeight)` — recomputes the step: `jmin(width/Constants::width, height/Constants::height)`, then walks `Constants::componentScaleSteps` in reverse and takes the first rung `<= ratio`, defaulting to the ladder floor if none fits.
- `[[nodiscard]] float getScale() const` — the current step.
- `GlobalScaleManager() = default` *(private)*.
- `float scale = 1.0f` *(private)* — the single owned value.

## Source files

**Documents this file:**
- [`src/Core/Managers/GlobalScaleManager.h`](src/Core/Managers/GlobalScaleManager.h)
- [`src/Core/Managers/GlobalScaleManager.cpp`](src/Core/Managers/GlobalScaleManager.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Generate/Overtone/TuningPanelComponent.h`](src/Generate/Overtone/TuningPanelComponent.h)
- [`src/Generate/Overtone/TuningPanelComponent.cpp`](src/Generate/Overtone/TuningPanelComponent.cpp)
