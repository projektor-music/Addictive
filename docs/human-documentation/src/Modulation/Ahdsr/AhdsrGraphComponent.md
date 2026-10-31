# AhdsrGraphComponent

## Related docs
- The curve function it is required to draw with, and nothing else: [`docs/human-documentation/src/Modulation/EnvelopeCurve.md`](docs/human-documentation/src/Modulation/EnvelopeCurve.md).
- Its own style config: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md).
- The parameters it binds: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- The other new control on the same card, which binds one parameter where this binds eight: [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md).
- [`docs/glossary.md`](docs/glossary.md) — **tension / shape**, **anchor AHDSR**, **fit action**, **visible span**.
- [`docs/conventions.md`](docs/conventions.md) — the Ctrl-for-finer-control modifier rule, which explicitly covers a non-parameter gesture such as this component's zoom.

## Role
The anchor amplitude envelope's directly-editable curve: five stages, four boundary handles and three curve-bend handles, drawn on one authored-zoom time axis.

## Design reasoning

**The graph is the reason this envelope is worth building rather than reusing a stock ADSR.** It edits the stage boundaries *and* the tension of each curved stage in place, which is the interaction the developer named from Serum. Everything below serves that.

**The horizontal axis is piecewise, and that is a design decision rather than a bug to fix.** The sustain segment is drawn at a fixed pixel width and excluded from the time scale entirely, because sustain has **no duration** — giving it one on a time axis would be a fiction, and any width chosen for it would be a lie about how long the note is held. So the axis is a real millisecond axis on each side of a fixed-width gap, at one shared scale. Two divider lines mark the gap, because without them the plateau reads as a stage with a duration, which is exactly the misreading a piecewise axis invites. The component's own header states this too, since a reader measuring the graph will otherwise conclude the axis is broken.

**Vertical is linear amplitude, not decibels** (settled during implementation, 2026-08-23). The sustain *parameter* is stored in dB, because that is the useful thing for a knob to control — a linear sustain knob spends most of its travel where the ear barely separates anything. The graph converts to linear gain for display, because the graph is a picture of what the signal does. So a sustain of −6 dB sits at half height rather than at nine tenths. The consequence, which the approval gate should judge: dragging the sustain corner is very non-uniform in dB terms, since the bottom half of the drag covers −6 dB down to −60 dB. The rejected alternative was a dB-scaled vertical axis, which makes the drag uniform but draws an envelope shape that is not the shape the signal has.

**There is one axis model — an authored zoom — and fit is an action rather than a mode** (developer's call, 2026-08-23, replacing the two-mode system this file originally described).

The graph first shipped with two modes: an *absolute* one at a shared millisecond-per-pixel scale, and a *fit* one that floored every stage at a grabbable width. Absolute was the default, but with no zoom yet pinned it derived its scale on every repaint so the envelope exactly filled the width — which is auto-fit under another name. **That inverted the mode's whole purpose.** The developer found it directly: *"if I set attack, hold, decay and release very low, the sustain still takes up just a little part of the graph, even though the other 4 stages are 0.1ms each, they look like they take up the most amount of time in the graph."* Four 0.1 ms stages were being *magnified* until they spanned the axis, so the mode meant to make short stages look short did the exact opposite by default.

**An authored default zoom is what fixes it.** At a fixed span, 0.4 ms of total envelope occupies a fraction of a pixel and the plateau dominates, which is the truthful picture. The fit behaviour does not disappear — it stops being automatic and becomes something the user asks for, with the same button.

**What that deleted, and why deleting it was a real simplification.** `ViewMode`, `fitWidths()` and `AhdsrGraphConfig::minStageWidth` all went, and with them the entire rate-vs-positional drag split: horizontal dragging is now **positional everywhere**. That split existed only because fit mode's scale depended on the durations, so a positional handle there would widen its own stage, push itself further from the pointer and chase outward. With one authored scale that feedback loop cannot exist, so the drag can simply put the boundary under the pointer and nothing has to be measured from the drag's start.

**A tension drag is biased toward the middle of its range, and is the one drag on this graph that is RELATIVE rather than positional (2026-09-03).** The developer's finding: *"tension in envelope slightly too sensitive, easy to get extreme values (high and low), yet hard to get useful values dialed in precisely in the middle range."* The cause was a straight linear map — the whole 0..1 shape range spent across one stage's pixel height, with `shapeForMidpointHeight` being exactly `1 - height`. `shapeDragResponse()` now bends that progression with an exponent above 1, so the same pixel of travel buys less parameter change near 0.5 and more near the ends. The extremes stay reachable and the map stays monotonic; they simply compress into less of the stage's height.

**The positional promise could not survive that, and it is worth being precise about why rather than treating it as a preference.** A bent map equals the identity at exactly three points — 0, 0.5 and 1 — so the handle cannot sit under the cursor anywhere else, whatever the drag does. The plan for this change kept the word "positional" for the reshaped drag; that was simply wrong, and the property was already gone the moment the middle was made finer. Given that it is gone either way, measuring from an anchor buys back what it costs: a handle grabbed slightly off-centre no longer snaps to the cursor, and pressing or releasing Ctrl mid-drag no longer jumps it.

**Ctrl makes the drag `Constants::ctrlFineDragRatio` finer, and re-anchors on both transitions.** The anchor is a *pair* — the cursor's progression and the handle's own — because once the response is bent the two live in different spaces: the cursor's is linear, the handle's is not. `shapeDragProgression()`, the exact inverse of the response curve, is what recovers the handle's side of it from the stored shape, which is what lets a drag begin from where the handle already is. Re-anchoring on the Ctrl *release* as well as the press is not symmetry for its own sake: without it, letting go of Ctrl after a careful fine adjustment would fling the handle to wherever the cursor had drifted.

**Rejected: a uniformly slower drag.** Equal precision everywhere, and much simpler — but it does not target the middle, which is the half of the finding that mattered, and it degrades the default feel across the whole range to fix one part of it. **Also rejected: a fine modifier alone**, which leaves the default sensitivity that was the actual complaint. **Also rejected: putting the response curve in [`EnvelopeCurve`](docs/human-documentation/src/Modulation/EnvelopeCurve.md)** — that namespace exists to hold the arithmetic the DSP and the graph *share*, so that the drawn line and the heard envelope cannot disagree. This function is input feel: nothing that renders or sounds may depend on it, and putting it there would invite exactly that. It is a static member of this component instead, public for the same reason `absoluteWidths()` is — so a suite can reach it without a mouse.

**The anchor's two halves were in different spaces, and that made one extreme unreachable (2026-09-04).** The developer's follow-up finding: *"I like how you made it more concentrated around 0.5 but it seems the min and max are not the same anymore, in that on one side of the curve I can make it more extreme than the other."* This is the bend's own bug rather than a complaint about the bend — `tensionDragExponent` is untouched and `shapeDragResponse()` keeps its shape.

The cause is arithmetic. `tensionAnchorCursor` is where the pointer is as a fraction of the stage's height, which is also exactly where the handle is *drawn*; `tensionAnchorValue` is that same height run back through `shapeDragProgression()`, the bend's inverse. The two are equal only at 0, 0.5 and 1 — everywhere else the inverse pushes away from the middle. A single shared offset then gives the cursor `anchorCursor` of room below it against a parameter needing `anchorValue` of travel to reach zero, and whenever those disagree one side runs out of pointer before it runs out of range. Measured on the shipped code, a handle at 0.4 could be driven to shape 0.999 downward but only 0.126 upward; its mirror at 0.6 was the reverse. Only from the exact centre were both ends reachable.

**`tensionDragProgression()` scales each side of the anchor independently**, so the parameter's remaining travel on a side is spread across the pointer's remaining room on that side. Both extremes then land on the stage's own top and bottom edges from any grab point. Three properties make it safe rather than merely correct: at the centre both gains are exactly 1, so the default feel is preserved *literally* and not approximately; the gains run 0.64–1.14 across the range, so no part of the drag becomes noticeably faster or slower; and a handle at height `h` and one at `1 - h` get the same pair of gains swapped, which is what "min and max are the same" means.

**The fine drag is deliberately exempt.** It keeps the uniform `anchorValue + delta / ctrlFineDragRatio`, because a fine drag exists to move the handle *less* than the pointer — reaching the ends is not something it is for, and rescaling it would contradict the ratio. The two maps agree exactly at `cursor == anchorCursor`, so the Ctrl transition stays jump-free even before the re-anchor runs.

**Rejected: making the coarse drag absolute again** — treat the cursor's stage height *as* the progression, with no anchor. It is the simplest possible fix and perfectly symmetric, and it reintroduces exactly what the paragraph above records as worth avoiding: the handle jumps to `shapeDragResponse(cursor)` the moment it is grabbed, and jumps again when Ctrl is released. **Also rejected: lowering `tensionDragExponent` toward 1** — the asymmetry shrinks as the bend does and vanishes at 1.0, where the bend is gone and so is the thing the developer asked for; that trades the wanted behaviour for the unwanted one. **Also rejected: re-anchoring every frame**, which makes the map locally correct and globally path-dependent — the same pointer position would give a different shape depending on how it got there, and dragging out and back would not return the curve to where it started.

**The exponent is expected to move.** 1.6 is a starting point tuned by hand, not derived from anything. `AhdsrTensionDragTests` is written to hold for *any* exponent above 1 — midpoint fixed, endpoints reachable, monotonic, symmetric, middle finer than the ends — so retuning it breaks no test. A case pinned to 1.6 would have been measuring the number instead of the property.

**The visible span is stored as a time, not as a millisecond-per-pixel.** A ms-per-pixel depends on the widget's width, so a stored one silently changes meaning the moment the card is resized; a time span does not. The scale is derived as `visibleMs / timeWidthPx` wherever it is needed. Same reasoning as `ampEnvTimeCentreMs` — state the musical fact, not its arithmetic consequence.

**Zoom holds the origin while the view is at the start, and holds the pointer once it is not** (developer's decision, 2026-08-23, immediately after the authored-zoom rework). Their words: *"I would like to make it so that it always zooms into the start of the graph, so the attack stage always stays visible... if they have scrolled the graph so the attack stage is not visible the scrolling will instead work like it does now."*

The load-bearing observation is which stage a pointer-anchored zoom destroys. Attack is drawn first, at the left edge, so zooming in with the cursor anywhere right of it pushes attack off-screen — and it is the stage a user is most often looking at while editing. A zoom that hides the thing being worked on is the wrong default, however correct the arithmetic.

**The predicate is `viewStartMs <= 0`, not "some of the attack is on screen"**, and the difference is the whole of the decision. The second reads closer to the stated intent, but honouring it requires *moving* `viewStartMs` back to zero — so a zoom performed after a partial scroll would jump the view sideways before zooming. Chosen instead: a zoom never moves the view unexpectedly. It either holds the origin or it holds the pointer, and which one it does depends only on where the view already is. The two rejected variants were "any part of the attack visible" (`viewStartMs < attackMs`) and "the whole attack visible", both of which can jump, and the second of which additionally flips modes on you when zooming out far enough.

**Shift+wheel scrolls the axis, which is what makes the anchoring rule liveable.** Without a scroll gesture, "anchor at the origin while at the origin" would be a trap — there would be no way to reach the other behaviour deliberately. Shift is read **live** via `getCurrentModifiersRealtime()`, the same rule the plugin applies to Ctrl, so it engages and disengages mid-gesture. Ctrl refines either gesture, per the plugin-wide finer-control modifier that explicitly covers non-parameter gestures.

**Shift+wheel is read from `deltaY`, and that was verified rather than assumed.** JUCE's Windows peer maps `WM_MOUSEWHEEL` to `deltaY` and only the separate `WM_MOUSEHWHEEL` to `deltaX` (`juce_Windowing_windows.cpp`, `doMouseWheel()`), so a shifted wheel on an ordinary mouse still arrives as a vertical delta — Shift is a mode flag here, not an axis. Reading `deltaX` instead would have produced a control that silently does nothing on the platform this is built for.

**The pan step is a fraction of the visible span, not a millisecond count.** `panStepFraction` (0.1) means one notch always moves the same *visible distance*, whatever the zoom. A fixed millisecond step would crawl when zoomed out and fly when zoomed in — the same argument that makes `zoomStepRatio` a multiplier rather than an absolute step.

**The view is published rather than kept private, so a scrollbar can mirror it** (2026-08-23). `getViewRange()`, `setViewStart()` and `onViewChanged` are the whole of that surface, and the graph stays the single source of truth — the bar holds no copy. `setViewStart()` deliberately does **not** fire `onViewChanged`, since an external control moving the view does not need telling about it, and notifying would loop back into whoever just called.

**`extentMs` stretches rather than clamping, and that was a decision with a rejected alternative.** It is the envelope's own total, *or* `startMs + visibleMs` when the view has been scrolled or zoomed past the end, whichever is larger. A fixed extent would be a tidier bar, but it would have to drag the view back inside itself whenever a stage was shortened — yanking the picture out from under someone zoomed in on the release tail. Letting the track grow instead means the view never moves except when the user moves it. A third option, extent plus a fixed percentage of headroom, was rejected as having the same jump in smaller form plus a number nobody could justify.

**`onViewChanged` also fires on a parameter change**, which looks wrong and is not: the view has not moved, but the envelope's total *is* the extent, so anything mirroring the view is out of date the moment a stage duration changes.

**A consequence accepted knowingly, and the reason the fit action matters.** At the default zoom, four 0.1 ms stages sit within a fraction of a pixel of each other, so their handles overlap and `handleAt()`'s nearest-wins-ties-to-the-earlier rule always returns `AttackEnd`. The other three are ungrabbable **until the fit action is pressed**, which rescales them apart. That is exactly the job fit mode used to do continuously, now done on request — so the action is not a convenience, it is what keeps a very short envelope editable at all.

**One expression covers all three curved stages.** The design states three formulas — attack `apply(p,s)`, decay `1 + (sustain−1)·apply(p,s)`, release `start·(1−apply(p,s))`. They are the same expression: `startLevel + (endLevel − startLevel) · apply(phase, shape)`. Substituting each stage's own start and end levels reproduces all three, including the sign flip that makes falling stages fall. Its inverse, used when a bend handle is dragged, is `(level − startLevel) / (endLevel − startLevel)` — the "normalise a falling stage back to a 0..1 progression" step the curve model requires of every caller. Without it, dragging a decay's bend upward would bend it the wrong way.

**The flat-stage guard is a real case, not defensive padding.** A decay into a 0 dB sustain runs from level 1 to level 1, and a release from a silent sustain runs from 0 to 0. Both have no visible bend, so a drag there has nothing it could mean; the parameter is left alone rather than divided by a vanishing denominator that would fling the shape to an extreme.

**Painting clips to the border box, not to the plotting area, and the difference is why the padding exists.** A handle at full level or at time zero is centred exactly on the plotting area's edge, so clipping there slices every one of them in half. The border box gives them the padding band to be drawn whole in, while still stopping a zoomed-out stage from spilling over the frame into the margin. This was found by looking at the first render, not by reasoning.

**Node handles are white; bend handles are hollow rings in the curve's colour.** The node handles are the primary controls and sit directly on top of the curve, so they have to out-contrast it — `Foreground_1` (#364450) was tried first and is a dark slate that all but disappears against the cyan. The bend handles are drawn hollow *and* smaller because they sit on the line itself, where a filled dot would read as part of the curve rather than as a control.

**The fit button sits in the padding band, not inside the plotting area** (2026-08-23). The padding exists so a handle at time zero or at full level is drawn whole instead of clipped in half by the frame — and the button is not a handle, so there is nothing for it to be held clear of. Positioning it against the border box instead of the content box buys back a corner the curve never reaches anyway: by the top right, an AHDSR has already fallen to sustain. It was also enlarged 18 px → 27 px (1.5×) in the same pass, because at 18 it read as an ornament rather than as something to press.

**The fit button is not a padlock.** [`docs/conventions.md`](docs/conventions.md) reserves the padlock for *state preservation* — "preserve this state across a mutating operation" — and reusing it for fit-to-view would give one symbol two unrelated meanings on the same interface. It carries the Phosphor `frame-corners` glyph instead, which reads as "fit this into view" — the whole of what pressing it does.

**One glyph, permanently.** While fit was a mode the button swapped between `frame-corners` and `corners-out`, each naming what the *next* click would do, and `ButtonIconComponent::setIcon()` was added for that swap. An action has one meaning, so the second glyph has no job — and `setIcon()` was **removed with it**, rather than left as an unused public setter on a shared component that nothing exercises. Re-adding it later is three lines.

**The codepoints were verified, not guessed.** Phosphor addresses glyphs by private-use-area codepoint, and a wrong one in that range renders a *different icon* rather than failing — so it cannot be caught by a compiler or a test. `res/Fonts/Icon.otf` carries no glyph names (its `post` table is version 3.0), so the font alone cannot identify them; the mapping was taken from the upstream package and cross-checked by confirming that the three codepoints already in the codebase match it exactly, and that the new ones are present in the font's own `cmap`.

**The zoom is bounded outward and unbounded inward (2026-09-22).** Multiplying `visibleMs` by the step
ratio with no ceiling let the wheel run long past the point where the envelope is a sliver in the
corner, so the picture stopped changing and the control read as stuck. The bound is stated as a
fraction of the axis the envelope must still occupy rather than as a millisecond ceiling, because a
ceiling would mean something different for a 50ms envelope than for a 5-second one. `maxVisibleMsFor()`
is pure and static so the bound is checkable as arithmetic rather than only through a gesture; zooming
in stays unbounded, since there is no point at which more detail is meaningless.

## History & evolution

**Created 2026-08-23**, as the fourth chapter of the anchor-AHDSR work and the first component under `src/Modulation/Ahdsr/`.

**Its first render was correct and looked wrong**, which cost the longest detour of the chapter. Four rebuilds appeared to change nothing, because `run_screenshot_tests.py` only writes the `.new.png` when `--details` is passed — so the image being inspected was frozen from the first run while the code underneath was already right. What settled it was a `std::cout` probe printing the resolved colour at paint time and disagreeing with the decoded PNG pixels: two sources disagreeing *inside one process* is the signature of a stale artefact, not a stale build.

**The screenshot baseline is posed rather than left at the defaults.** At the registered defaults the envelope is degenerate as a regression baseline — sustain sits at 0 dB, so the decay stage is a flat line at full level, and hold is zero-length. A regression in the decay curve, the sustain level or the hold segment would all render identically to a correct one. The entry therefore sets every stage to a visible length and bends every curve off linear. Because the screenshot harness shares **one processor** across all its entries, that posing leaks into any later entry reading the same parameters — so the `KnobComponent` entry now restates its own parameter value rather than trusting the default to still be in place.

**The sustain plateau was widened 40 px → 80 px at the approval gate**, its first authored value to be reacted to rather than defended. It changed nothing in this file — the width is read from the config and flows through `absoluteWidths()` untouched, because it is not a duration — but it moved both screenshot baselines, and it exposed the axis problem the gate really found: while the axis auto-fitted, the four time stages always expanded to fill whatever the plateau left, so a wider plateau made short stages *look* correct without making the axis truthful.

**The two-mode axis was then replaced by a single authored zoom**, which is what actually fixed that — see the axis-model reasoning above. Net effect on this file: `ViewMode`, `viewMode`, `fitWidths()` and `dragStartStageWidth` deleted; `std::optional<float> msPerPixel` replaced by a plain `float visibleMs`; two new pure statics, `msPerPixelFor()` and `fitVisibleMs()`, so the fit action and the scale derivation are both testable without a component. `dragStartTimes` went too, unlisted in the plan but unused the moment the rate-based branch did: it existed only so a rescale mid-drag could not feed back into the drag, and there is no longer a rescale mid-drag.

**`defaultVisibleMs` was authored at 2000 ms and confirmed by eye** rather than derived. At that span the posed baseline envelope (570 ms in total) fills roughly the left 43% of the graph — visibly not filling it, which is the bug being fixed, and visibly not a sliver. 1000 ms and 4000 ms were the alternatives put side by side; 2000 was kept.

## Open questions / friction with Plugin-vision

- **Only the pure layout functions and the tension response are unit-tested.** `absoluteWidths()`, `msPerPixelFor()`, `fitVisibleMs()`, `shapeDragResponse()`/`shapeDragProgression()` (2026-09-03) and `tensionDragProgression()` (2026-09-04) are static and pure precisely so a suite could exist for them. Hit-testing, the drag-to-parameter writes and the wheel zoom all need a live pointer and are **manually verified only** — the screenshot harness captures idle state, so it cannot cover interaction. `fitToEnvelope()` is covered only in its pure half: the span it computes is tested, the button click that calls it is not.
- ~~**Panning has no gesture of its own.**~~ **Resolved 2026-08-23** — Shift+wheel scrolls the axis. It arrived together with the origin-anchored zoom, and had to: anchoring at the origin is only tolerable if there is a deliberate way to leave the origin.
- **Nothing stops the view scrolling past the end of the envelope**, and this is a **known issue rather than a settled decision** (the developer's own framing, 2026-08-23: not worth tackling now, likely worth fixing later). `viewStartMs` is clamped at zero but has no upper bound, so Shift+wheel scrolls into empty axis indefinitely and the scrollbar's track grows to follow, shrinking the thumb toward nothing. The fit action is the only way back.

  The reason it is *unfixed* rather than *chosen* is worth keeping straight: a hard stop at the envelope's total would fight a user zoomed in on the release tail, which is exactly why `extentMs` stretches — but declining one bad bound is not the same as having picked a good one. Whatever eventually fixes it has to survive the same test: a limit that moves when a stage duration changes will drag the view with it, so a cap on *how much empty axis may follow the envelope* is more likely to work than an absolute end.
- **Nothing constrains a stage boundary against its neighbours.** Each handle writes its own parameter clamped to that parameter's own range, so nothing stops a drag from producing a shape that is awkward to read — the axis simply rescales around it.
- **The sustain corner's vertical drag is non-uniform in dB**, as noted above. Whether that is acceptable is a gate question.
- **The sustain corner did not get the tension drag's treatment.** It falls through the same `dragVertically()` and is still positional, un-biased and without a fine drag — deliberately out of scope for the 2026-09-03 change, which was about tension alone. If the same complaint arrives for the sustain level, note that it is a *dB* axis and would want its bias chosen against decibels rather than against linear gain.
- **The two drag styles on this graph now differ.** Boundaries are positional; tension handles are relative. That reads as an inconsistency and is defensible only because of the bent response — if the bias were ever removed, the tension drag should go back to positional rather than stay relative on its own.
- **Most pixel values are still first drafts** for the approval gate: the 270-degree of the graph's sizing, the 1.25 zoom step, the 9 px grab radius. The sustain plateau (80 px) and the default visible span (2000 ms) are the two that have been reacted to and settled — see [`AhdsrGraphConfig.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md).
- **A very short envelope is only editable via the fit action.** Overlapping handles resolve to `AttackEnd` by the tie rule, so three of the four boundaries cannot be grabbed until fit rescales them apart. Accepted knowingly, but it means a user who does not find the button has no way through.

## Reference

- `AhdsrGraphComponent(ConfigKeys::AhdsrGraphType, ParameterRegistry&)` — resolves the config, binds and listens on all eight envelope parameters, builds the fit-action button, starts the axis at `defaultVisibleMs`.
- `~AhdsrGraphComponent()` — deregisters from all eight.
- `struct StageTimes` — the five drawn values; `sustainLevel` is a **linear gain**, already converted from dB.
- `struct SegmentWidths` — the five drawn segment widths, plus `timeWidth()` for the four that the time axis covers.
- `static SegmentWidths absoluteWidths(const StageTimes&, float msPerPixel, float plateauPx)` — pure; one shared scale.
- `static float shapeDragResponse(float progression)` — pure; bends a tension drag's linear progression toward the middle of its range by `Constants::tensionDragExponent`. Symmetric about 0.5, monotonic, onto the full range, input clamped.
- `static float shapeDragProgression(float response)` — pure; its exact inverse, so a drag can start from the handle's current value.
- `static float tensionDragProgression(float cursor, float anchorCursor, float anchorValue)` — pure; maps a cursor height onto the drag's progression from an anchored pair, scaling each side of the anchor separately so both extremes stay reachable from any grab point. Continuous at the anchor, monotonic across it, clamped to 0..1.
- `static float msPerPixelFor(float visibleMs, float timeWidthPx)` — pure; the scale a span implies. Both arguments floored positive, so it never returns or divides by zero.
- `static float fitVisibleMs(const StageTimes&)` — pure; the span that makes the envelope exactly fill the axis, floored positive.
- `struct ViewRange { startMs, visibleMs, extentMs }` — everything an external scrollbar needs. `extentMs` stretches to `startMs + visibleMs` rather than clamping the view.
- `ViewRange getViewRange() const` — the current view.
- `void setViewStart(float)` — scrolls the axis, clamped at zero. Silent: does not fire `onViewChanged`.
- `std::function<void()> onViewChanged` — fired after the graph itself moves the view, or after a parameter change resizes the extent.
- `void paint(juce::Graphics&) override` — background, dividers, curve fill, curve stroke, handles, border. Clips to the border box.
- `void resized() override` — places the fit button top-right over the plotting area.
- `void mouseDown / mouseDrag / mouseUp(const juce::MouseEvent&) override` — grab, apply, release; the sustain corner is the one handle opening two gestures.
- `void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override` — zooms, or scrolls with Shift held. Zoom anchors at time zero while `viewStartMs` is zero and at the pointer otherwise; Shift scrolls by `panStepFraction` of the visible span, clamped at zero. Ctrl refines either. Both modifiers read live.
- `std::optional<ConfigKeys::EdgeType> getMarginKey() / getPaddingKey() const override` — pure forwards.
- `enum class Handle` *(private)* — the seven draggable points plus `None`, boundary handles first.
- `enum ParamIndex` *(private)* — index into the eight bound parameters, so binding/listening/reading can be loops.
- `static juce::Colour colour(ConfigKeys::StateColorType)` *(private)* — the base colour of a role.
- `float parameterValue(int) const` *(private)* — a bound parameter denormalised through its own range.
- `StageTimes currentTimes() const` *(private)* — all five drawn values, sustain converted dB to gain.
- `float timeWidthPx(juce::Rectangle<float>) const` *(private)* — the plotting area minus the fixed plateau.
- `float effectiveMsPerPixel(juce::Rectangle<float>) const` *(private)* — `visibleMs` over that width.
- `void fitToEnvelope()` *(private)* — the fit action: spans the axis over the envelope, resets `viewStartMs`, notifies, repaints. One shot.
- `void notifyViewChanged()` *(private)* — invokes `onViewChanged` if anything is listening.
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
- Fields *(private)*: `config`, `parameters` (eight), `fitButton`, `visibleMs` (initialised from the config), `viewStartMs`, `grabbed`.

## Source files

**Documents this file:**
- [`src/Modulation/Ahdsr/AhdsrGraphComponent.h`](src/Modulation/Ahdsr/AhdsrGraphComponent.h)
- [`src/Modulation/Ahdsr/AhdsrGraphComponent.cpp`](src/Modulation/Ahdsr/AhdsrGraphComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Modulation/Ahdsr/AhdsrGraphConfig.h`](src/Modulation/Ahdsr/AhdsrGraphConfig.h)
- [`src/Modulation/EnvelopeCurve.h`](src/Modulation/EnvelopeCurve.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)

## Keyboard navigation (2026-10-04)

- The graph is a level of its seven handles, which the developer chose to make stops that arrows move in X and Y while adjusting; an axis a handle does not drive does nothing.
- One press moves a handle as far as the key step's screen pixels would, so keys and drag agree, and each press is one host gesture on every parameter it writes.
- The fit button carries a Title Case title, since it shows only an icon.

**Handles at their true positions (2026-10-29).** Handles are drawn after the frame at their true points instead of being clamped right by their radius, a handle whose centre leaves the border box is neither drawn nor grabbable, and a tension handle hides while its stage is narrower than `minTensionStageWidth`, because the clamp put handles where the line is not and a steep stage stacked the bend handle on its boundaries.

## Handles replace the wheel (2026-10-31)

The developer removed wheel zoom and Shift+wheel pan from the envelope graph in favour of two zoom handles on its scrollbar, so the wheel over a card in the rack scrolls the rack.
