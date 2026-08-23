# AhdsrGraphComponent

## Related docs
- The curve function it is required to draw with, and nothing else: [`docs/human-documentation/src/Modulation/EnvelopeCurve.md`](docs/human-documentation/src/Modulation/EnvelopeCurve.md).
- Its own style config: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md).
- The parameters it binds: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- The other new control on the same card, which binds one parameter where this binds eight: [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md).
- [`docs/glossary.md`](docs/glossary.md) — **tension / shape**, **anchor AHDSR**, **fit mode**.
- [`docs/conventions.md`](docs/conventions.md) — the Ctrl-for-finer-control modifier rule, which explicitly covers a non-parameter gesture such as this component's zoom.

## Role
The anchor amplitude envelope's directly-editable curve: five stages, four boundary handles, three curve-bend handles, two view modes.

## Design reasoning

**The graph is the reason this envelope is worth building rather than reusing a stock ADSR.** It edits the stage boundaries *and* the tension of each curved stage in place, which is the interaction the developer named from Serum. Everything below serves that.

**The horizontal axis is piecewise, and that is a design decision rather than a bug to fix.** The sustain segment is drawn at a fixed pixel width and excluded from the time scale entirely, because sustain has **no duration** — giving it one on a time axis would be a fiction, and any width chosen for it would be a lie about how long the note is held. So the axis is a real millisecond axis on each side of a fixed-width gap, at one shared scale. Two divider lines mark the gap, because without them the plateau reads as a stage with a duration, which is exactly the misreading a piecewise axis invites. The component's own header states this too, since a reader measuring the graph will otherwise conclude the axis is broken.

**Vertical is linear amplitude, not decibels** (settled during implementation, 2026-08-23). The sustain *parameter* is stored in dB, because that is the useful thing for a knob to control — a linear sustain knob spends most of its travel where the ear barely separates anything. The graph converts to linear gain for display, because the graph is a picture of what the signal does. So a sustain of −6 dB sits at half height rather than at nine tenths. The consequence, which the approval gate should judge: dragging the sustain corner is very non-uniform in dB terms, since the bottom half of the drag covers −6 dB down to −60 dB. The rejected alternative was a dB-scaled vertical axis, which makes the drag uniform but draws an envelope shape that is not the shape the signal has.

**Two view modes, and what separates them is a trade, not "fits or doesn't".**

- **Absolute** (the default) uses one shared millisecond-per-pixel scale, so relative durations are honest: a 2 ms attack really is drawn 250 times narrower than a 500 ms decay. The accepted cost is that very short stages become hard to grab.
- **Fit** floors every stage at a grabbable width and shares the remaining space out in proportion to duration, so the whole envelope is always in view and every handle is always reachable. The cost is that time is no longer comparable between stages.

**Fit mode floors first and shares the remainder — the order matters.** The obvious implementation (allocate proportionally, then clamp short stages up to the floor) overflows the available space by exactly however much the clamping added. Flooring first and distributing only `available − 4 × floor` makes both guarantees hold at once: every stage stays grabbable *and* the four still sum exactly to the space available. When there is not even room for four floors, the floor is abandoned rather than allowed to overflow — that is a graph too small to edit in either mode, and staying inside the component is the guarantee that survives.

**Horizontal dragging is positional in absolute mode and rate-based in fit mode** (developer's call, 2026-08-23). Absolute mode's scale does not depend on the durations, so a handle can sit exactly under the pointer. Fit mode's scale *does*: a positional handle there would widen its own stage, which widens that stage's share of the graph, which pushes the handle further right — a feedback loop that makes the handle chase the pointer outward. So in fit mode the drag converts distance to a duration delta at the stage's pixels-per-millisecond, measured from the drag's start so the rescale a drag causes cannot feed back into it. The two rejected options: positional in both modes (accepting the rubber-banding), and making fit mode view-only for boundaries — the latter rejected because the mode a user reaches for when a stage is too small to grab would be the one that will not let them grab it.

**A zero-length stage borrows the whole axis's scale.** In fit mode a stage sitting at 0 ms has a rate of `0 ms / 12 px` = zero, so dragging it would do nothing — defeating the exact case the floor exists for. When a stage's duration is zero it converts using the whole time axis's scale instead.

**One expression covers all three curved stages.** The design states three formulas — attack `apply(p,s)`, decay `1 + (sustain−1)·apply(p,s)`, release `start·(1−apply(p,s))`. They are the same expression: `startLevel + (endLevel − startLevel) · apply(phase, shape)`. Substituting each stage's own start and end levels reproduces all three, including the sign flip that makes falling stages fall. Its inverse, used when a bend handle is dragged, is `(level − startLevel) / (endLevel − startLevel)` — the "normalise a falling stage back to a 0..1 progression" step the curve model requires of every caller. Without it, dragging a decay's bend upward would bend it the wrong way.

**The flat-stage guard is a real case, not defensive padding.** A decay into a 0 dB sustain runs from level 1 to level 1, and a release from a silent sustain runs from 0 to 0. Both have no visible bend, so a drag there has nothing it could mean; the parameter is left alone rather than divided by a vanishing denominator that would fling the shape to an extreme.

**Painting clips to the border box, not to the plotting area, and the difference is why the padding exists.** A handle at full level or at time zero is centred exactly on the plotting area's edge, so clipping there slices every one of them in half. The border box gives them the padding band to be drawn whole in, while still stopping a zoomed-out stage from spilling over the frame into the margin. This was found by looking at the first render, not by reasoning.

**Node handles are white; bend handles are hollow rings in the curve's colour.** The node handles are the primary controls and sit directly on top of the curve, so they have to out-contrast it — `Foreground_1` (#364450) was tried first and is a dark slate that all but disappears against the cyan. The bend handles are drawn hollow *and* smaller because they sit on the line itself, where a filled dot would read as part of the curve rather than as a control.

**The view-mode toggle is not a padlock.** [`docs/conventions.md`](docs/conventions.md) reserves the padlock for *state preservation* — "preserve this state across a mutating operation" — and reusing it for fit-to-view would give one symbol two unrelated meanings on the same interface. The toggle carries two Phosphor glyphs instead, one per mode, each naming what the *next* click does: `frame-corners` offers to fit the envelope into view, `corners-out` offers to return to true relative durations. Swapping the glyph is what `ButtonIconComponent::setIcon()` was added for.

**The codepoints were verified, not guessed.** Phosphor addresses glyphs by private-use-area codepoint, and a wrong one in that range renders a *different icon* rather than failing — so it cannot be caught by a compiler or a test. `res/Fonts/Icon.otf` carries no glyph names (its `post` table is version 3.0), so the font alone cannot identify them; the mapping was taken from the upstream package and cross-checked by confirming that the three codepoints already in the codebase match it exactly, and that the new ones are present in the font's own `cmap`.

## History & evolution

**Created 2026-08-23**, as the fourth chapter of the anchor-AHDSR work and the first component under `src/Modulation/Ahdsr/`.

**Its first render was correct and looked wrong**, which cost the longest detour of the chapter. Four rebuilds appeared to change nothing, because `run_screenshot_tests.py` only writes the `.new.png` when `--details` is passed — so the image being inspected was frozen from the first run while the code underneath was already right. What settled it was a `std::cout` probe printing the resolved colour at paint time and disagreeing with the decoded PNG pixels: two sources disagreeing *inside one process* is the signature of a stale artefact, not a stale build.

**The screenshot baseline is posed rather than left at the defaults.** At the registered defaults the envelope is degenerate as a regression baseline — sustain sits at 0 dB, so the decay stage is a flat line at full level, and hold is zero-length. A regression in the decay curve, the sustain level or the hold segment would all render identically to a correct one. The entry therefore sets every stage to a visible length and bends every curve off linear. Because the screenshot harness shares **one processor** across all its entries, that posing leaks into any later entry reading the same parameters — so the `KnobComponent` entry now restates its own parameter value rather than trusting the default to still be in place.

**The sustain plateau was widened 40 px → 80 px at the approval gate**, its first authored value to be reacted to rather than defended. It changes nothing in this file — the width is read from the config and flows through `absoluteWidths()`/`fitWidths()` untouched, because it is not a duration — but it moves both screenshot baselines, and it exposes the axis problem the gate really found: at auto-fit, the four time stages always expand to fill whatever the plateau leaves, so a wider plateau makes short stages *look* correct without making the axis truthful. Fixing that is the zoom-by-default rework, not this change.

## Open questions / friction with Plugin-vision

- **Only the pure layout functions are unit-tested.** `absoluteWidths()` and `fitWidths()` are static and pure precisely so a suite could exist for them. Hit-testing, the drag-to-parameter writes and the wheel zoom all need a live pointer and are **manually verified only** — the screenshot harness captures idle state, so it cannot cover interaction.
- **Absolute-mode panning has no gesture of its own.** `viewStartMs` moves only as a side effect of zooming about the pointer. Once zoomed in there is no way to pan without zooming, which is likely to feel like a missing feature rather than a deliberate omission.
- **Nothing constrains a stage boundary against its neighbours.** Each handle writes its own parameter clamped to that parameter's own range, so nothing stops a drag from producing a shape that is awkward to read — the axis simply rescales around it.
- **The sustain corner's vertical drag is non-uniform in dB**, as noted above. Whether that is acceptable is a gate question.
- **Two glyph choices and most pixel values are still first drafts** for the approval gate: the 270-degree of the graph's sizing, the 12 px fit floor, the 1.25 zoom step, the 9 px grab radius. The sustain plateau is the one that has been reacted to and settled — see `AhdsrGraphConfig.md`.

## Reference

- `AhdsrGraphComponent(ConfigKeys::AhdsrGraphType, ParameterRegistry&)` — resolves the config, binds and listens on all eight envelope parameters, builds the view-mode toggle.
- `~AhdsrGraphComponent()` — deregisters from all eight.
- `enum class ViewMode { Absolute, Fit }` — which of the two axis models is in use.
- `struct StageTimes` — the five drawn values; `sustainLevel` is a **linear gain**, already converted from dB.
- `struct SegmentWidths` — the five drawn segment widths, plus `timeWidth()` for the four that the time axis covers.
- `static SegmentWidths absoluteWidths(const StageTimes&, float msPerPixel, float plateauPx)` — pure; one shared scale.
- `static SegmentWidths fitWidths(const StageTimes&, float availablePx, float plateauPx, float minStagePx)` — pure; floor-then-share.
- `void paint(juce::Graphics&) override` — background, dividers, curve fill, curve stroke, handles, border. Clips to the border box.
- `void resized() override` — places the toggle top-right over the plotting area.
- `void mouseDown / mouseDrag / mouseUp(const juce::MouseEvent&) override` — grab, apply, release; the sustain corner is the one handle opening two gestures.
- `void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override` — absolute-mode zoom about the pointer; a no-op in fit mode.
- `std::optional<ConfigKeys::EdgeType> getMarginKey() / getPaddingKey() const override` — pure forwards.
- `enum class Handle` *(private)* — the seven draggable points plus `None`, boundary handles first.
- `enum ParamIndex` *(private)* — index into the eight bound parameters, so binding/listening/reading can be loops.
- `static juce::Colour colour(ConfigKeys::StateColorType)` *(private)* — the base colour of a role.
- `float parameterValue(int) const` *(private)* — a bound parameter denormalised through its own range.
- `StageTimes currentTimes() const` *(private)* — all five drawn values, sustain converted dB to gain.
- `float effectiveMsPerPixel(juce::Rectangle<float>, const StageTimes&) const` *(private)* — the pinned scale, or an auto-fit one before the first zoom.
- `float timeOriginX(juce::Rectangle<float>) const` *(private)* — where the time ruler begins; the plot's left edge except after a zoom.
- `static float boundaryX(float originX, const SegmentWidths&, int segmentsBefore)` *(private)*.
- `static float levelToY(juce::Rectangle<float>, float)` / `static float yToLevel(juce::Rectangle<float>, float)` *(private)*.
- `std::array<juce::Point<float>, 7> handlePositions(...) const` *(private)*.
- `Handle handleAt(juce::Point<float>) const` *(private)* — nearest within the grab radius; ties go to the boundary handles.
- `static void appendStageCurve(...)` *(private)* — one stage sampled from `EnvelopeCurve::apply()` at pixel resolution.
- `void setRangedParameter(int, float)` *(private)* — writes a value in the parameter's own units, clamped.
- `void dragBoundaryHorizontally(...)` / `void dragVertically(...)` *(private)*.
- `void parameterValueChanged(int, float) override` *(private)* — hops to the message thread via a `SafePointer`.
- `void parameterGestureChanged(int, bool) override` *(private)* — empty.
- Fields *(private)*: `config`, `parameters` (eight), `viewModeButton`, `viewMode`, `msPerPixel` (empty = auto-fit), `viewStartMs`, `grabbed`, `dragStartTimes`, `dragStartStageWidth`.

## Source files

**Documents this file:**
- [`src/Modulation/Ahdsr/AhdsrGraphComponent.h`](src/Modulation/Ahdsr/AhdsrGraphComponent.h)
- [`src/Modulation/Ahdsr/AhdsrGraphComponent.cpp`](src/Modulation/Ahdsr/AhdsrGraphComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Modulation/Ahdsr/AhdsrGraphConfig.h`](src/Modulation/Ahdsr/AhdsrGraphConfig.h)
- [`src/Modulation/EnvelopeCurve.h`](src/Modulation/EnvelopeCurve.h)
- [`src/Tests/UnitTests/AhdsrGraphLayoutTests.cpp`](src/Tests/UnitTests/AhdsrGraphLayoutTests.cpp)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)
