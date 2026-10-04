# HarmonicEditor

## Related docs
- Module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md) — including why this Unit lives here rather than in `Graphics/Units/`.
- Base class: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- Its config: [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md) — the zoom/slope/snap values, and why three related values deliberately are not in it.
- Components it composes: [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md), [`docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md), [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md), [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.md).
- The state it drives: [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md), declared in [`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md), polled through [`docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md) and typed into through [`docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md`](docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md). It drove [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md) until 2026-08-28 and now touches no host parameter at all.
- The engine that consumes what it writes: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- [`docs/conventions.md`](docs/conventions.md) → "Ctrl → finer control"; [`docs/lessons.md`](docs/lessons.md) → the 2026-07-04 `jlimit` crash entry.

## Role
The editing surface for all 512 harmonics: a scrollable bank of paired volume and phase sliders, with zoom and slope controls.

## Design reasoning

**The slope control is the reason this component is interesting, and it is a display transform, not a parameter.** It renders the *same* harmonic data along a continuum: **absolute values** at slope 0, and **relative to a standard sawtooth series** at slope 1. At slope 1, a harmonic sitting exactly on the default saw amplitude (`0.67/(i+1)`) draws at the slider's midpoint, so a correctly-shaped saw reads as a flat line of half-height bars instead of a decaying curve — which is what makes deviations from the series legible at high harmonic indices, where absolute values are all tiny.

**That forces manual parameter wiring.** `calculateSlopedSliderValue()` maps storage → display and `calculateInverseSlopedSliderValue()` maps display → storage. A JUCE `SliderAttachment` binds the two directly with no hook to insert that conversion, so it could never have been used here. Since 2026-08-28 the point is moot in a stronger way: there is no parameter to attach to at all. `onValueChange` de-slopes and calls `DomainStateRegistry::set()` with no gesture brackets — there is no host to record one — and a watch slopes the value back on the return trip.

> **Codebase-wide note:** there are **no `Attachment` usages anywhere in `src/`** — every parameter-bound control wires by hand. That uniformity is **not a designed decision**; only this component's need was forced. It is maintained as a **provisional implementation rule with no design value**, and the developer is in favour of returning to JUCE attachments if a design can be found around them. What *is* design-valued is the rule it produced: **never ship half-wired bindings — both directions must be thought about from the start.**

**Nothing here is a host parameter any more, and the component stopped taking a `ParameterRegistry` at all on 2026-08-28.** Both banks are domain state: 1,024 `APVTS::Listener` registrations and their two `callAsync` marshals were replaced by **two** [`DomainStateWatcher`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md) watches, one per array, both at divisor 4. The `juce::AudioProcessorValueTreeState::Listener` base and `parameterChanged()` went with them, and with them the last thing in this component that could arrive on the audio thread.

**One watch per array rather than one per bar, and two rather than one.** Per array, because an entry's version counter moves for *any* element — 512 watches would be 512 reads of the same number and 512 identical callbacks. Two rather than one, because the two arrays are two entries with two counters, which is precisely what keeps a phase edit from walking the volume bank. The cost is that a bank cannot tell *which* of its bars changed and refreshes all 512; that was already the shape of the slope handler, and it is provably affordable — a full-bank refresh runs at drag rate today, so one at ≤15 Hz is cheaper than what already ships.

**`refreshVolumeBarsFromState()` is the one place volume bars are written**, called from three sites that all mean the same thing — the watch, the slope slider, and once at construction. The seed is load-bearing rather than defensive: a watch never fires on registration, so without it an editor reopened over an edited patch would come up showing the saw it opened on. Extracting it merged two loops that had drifted into near-copies of each other.

**`refreshPhaseBarsFromState()` is its counterpart and is deliberately a separate function**, not a branch inside one shared loop — separate entries mean separate callbacks, and folding them together would reintroduce exactly the cross-bank repaint that declaring two entries avoided. It is four lines where the volume version is twenty, and that asymmetry is the whole difference between the two arrays: phase is untransformed, so there is no slope to apply, no midpoint snap, and no reset target to recompute. Its reset target is authored once at construction instead, since nothing can move it.

**A drag suspends the refresh, and it has to.** Without the guard a drag fights its own echo: the value the drag writes arrives back through the watch a tick later, de-sloped and re-snapped, and would be written over the position the mouse is still holding. `onDragStart`/`onDragEnd` were already wired for the viewport's scroll mode, so the hooks cost nothing new; the end hook catches up in one go, since every refresh the drag suppressed said the same thing.

**One `refreshSuspended` bool covers both banks, not one per bank.** Only one bar can be dragged at a time, so a second flag would never be independently true — and because a drag on either bank suspends *both* refreshes, the end of a drag has to catch both up, which is what `refreshBarsFromState()` is for.

**One behaviour genuinely changed in the merge, and it is worth stating rather than discovering.** The old slope handler always passed `snapToHalf = true`; the old listener path read the Ctrl key live. The merged function reads Ctrl live for *both*, so **holding Ctrl while dragging the slope to exactly 1.0 no longer re-snaps bars onto the midpoint**. That is a strictly more consistent rule — Ctrl suspends the snap everywhere — and the difference is confined to slope exactly 1.0, where the snap is the only thing that fires. The double-click reset target still uses the unconditional form, exactly as the slope handler did.

**Writes go through `DomainStateRegistry::set()` with no gesture brackets**, where the old path opened and closed a host change gesture around every write. There is no host to record one: that is precisely why these values left the APVTS.

**Deferring creates a lifetime problem, which a `SafePointer` solves.** Both lambdas capture a `juce::Component::SafePointer<HarmonicEditor>` and bail if it has gone null. The destructor's `removeParameterListener()` calls prevent *new* callbacks but cannot recall one already sitting in the message queue, so a bare `this` was a use-after-free reachable by closing the plugin window while a harmonic parameter was moving. This is the same defect and the same fix as `TextLabelDraggableComponent::parameterValueChanged`; that sibling was fixed first, and this one was **knowingly left behind** at the time because the step in question only asked that the risk be *checked*, and widening it to a second component would have blown the step's scope. It was parked in that plan's Known-issues list and cleared from there on 2026-08-19.

**Typed entry works in parameter space, and that is the one ruling this component's slope forced (2026-08-25).** Right-click on any bar raises [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md), and **the popup always shows and accepts the true parameter value, never the sloped display value.** The reason is stated above and applies directly: slope is a *display transform, not a parameter*, so one typed number should always mean one thing regardless of where an unrelated control sits.

**Two alternatives were rejected, and both are defensible.** *Display space* — the popup's number would match the bar, which is the intuitive thing; but the same typed value would then mean different things depending on the slope control, and the popup would have to announce which space it was in to be honest about that. *Editing only at slope 0* — no ambiguity at all, at the price of a gesture that silently stops working as you move a nearby control.

**The accepted cost is worth stating plainly: at slope 1 the popup's number will not match the bar's height.** That is precisely when the popup is most useful, since slope 1 is exactly when the true value is hardest to read off the screen — so the mismatch is the feature's value, not a defect in it.

**Since 2026-08-28 the bars are handed an [`EditableParameter`](docs/human-documentation/src/Core/Parameters/EditableParameter.md) rather than a `juce::RangedAudioParameter`**, and this component owns one [`DomainStateEditableParameter`](docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md) per bar to supply it — 1,024 of them, built in the same loop that builds the bars. Nothing else could own them: a bar is deliberately unaware of what its typed entry writes to. The adapter arrays are declared **before** the bar arrays so they are destroyed *after* them, because a bar takes its open popup down with it and that popup deregisters from the editable on the way out.

**It costs nothing in code, which is the point.** The popup reads and writes the parameter directly, so the conversion is simply not involved. The rule is enforced by the popup **never touching the slider**, not by a conversion being applied correctly — which is why [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.md)'s parameter pointer is entry-only and registers no listener of its own. Phase bars need no special handling at all: they are untransformed, so the two spaces already coincide there.

**The two conversions became public in the same change.** They express a domain relationship the rest of the system now depends on, and being static and pure is what lets `HarmonicEditorParameterSpaceTests` assert it without a UI event. The load-bearing assertion there is that at slope 1 the transform is **not** the identity — because the failure this guards is invisible at slope 0, where the two spaces coincide, so a future change routing typed entry through the slider would look correct by default and be wrong everywhere else.

**Snapping is modal, and Ctrl suspends it.** Values within the config's `snapAmount` (0.03) of 0.5 snap there, **but only at slope exactly 1.0** — the midpoint is only musically meaningful (the standard series) when fully in relative mode. Holding Ctrl disables it, read live via `getCurrentModifiersRealtime()` so it engages mid-drag. This is the general "Ctrl → finer control" convention; the snap itself is the local part.

**Double-click reset is slope-aware**, and has to be: the reset value lives in *display* space, so under a non-zero slope resetting to the raw default would jump to the slope-0 position rather than to the standard series at the current slope. The slope slider's `onValueChange` therefore re-computes every slider's `setDoubleClickReturnValue` as well as its displayed value. *(The developer's own read: a reset target depending on another parameter is "not a very common pattern, but has to work here" — treat it as component-specific rather than a general pattern.)*

**Zoom is a pixel width per harmonic column, not a fraction** (the config's `zoomMin=5`..`zoomMax=40`). `resized()` sizes the content panel to `harmonicSliderWidth × harmonicAmount` and the viewport scrolls it. Below `textWidthThreshold` (12px) the harmonic-number labels are hidden outright rather than shrunk — a legibility floor rather than a continuous scale.

**Scroll position is preserved across zoom by *fraction*, not by pixel.** `repositionViewport()` records where the viewport's centre sits within the content, then restores that fraction after resizing — except when anchored near the left edge (x < 10), which pins to 0 so zooming out from the start doesn't drift. Without this, changing zoom would throw the user to an unrelated part of the series.

**Drag-scroll is suspended while a slider is being dragged** (`onDragStart`/`onDragEnd` toggle the viewport's `ScrollOnDragMode`), otherwise a vertical slider drag inside a horizontally drag-scrolling viewport fights itself.

## History & evolution

**It had no file for most of its life.** The harmonic editor was born inside [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) at `58de49f` (2025-11-09, "started implementation of harmonic series editor on interface" — the same commit that added the horizontal viewport) and stayed there until the **2026-06-25 extraction**, which has no commit of its own. Why it was extracted, and why into a generator-local `Units/` folder, is in [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).

### The slope feature's four homes

Getting slope right in Nov/Dec 2025 was, in the developer's words, "a nightmare." The interaction model "is very unique and relies on a lot of audio background knowledge to understand why both input methods should work the way they do," and the assisting LLM "was not familiar with this part" and "had a hard time nailing where in the codebase it should implement the slope feature." It was tried, in order:

1. **The parent class** — i.e. [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md), where `calculateSlopedSliderValue`/`calculateInverseSlopedSliderValue` were private members right through the old repo's end.
2. **The sliders' `LookAndFeel`** — the 2025 `SlopedBoxSliderLookAndFeel`, which computed the visual value inside `drawLinearSlider()`. This failed concretely and is the best-documented failure: the scaling worked and morphed smoothly, but **the sliders stopped responding usably at any slope above 0**. Because the transform lived in the *drawing* code, the slider's own value resolution was unchanged, and after scaling, individual value steps became so large that sliders snapped straight from 0 to 0.5. Attempts to fix it by raising slider resolution (`setRange(0.0, 1.0, 0.0000001f)`) and drag sensitivity **both failed**, and the developer's own conclusion at the time was that the fix was "untying it" — moving the scaling out of the drawing and into the component's logic.
3. **The slider function itself.**
4. **`HarmonicEditor` owns it** ← current. It "feels correct because it is behavior local to that component and all the controls are captured in there."

**So the final placement rule is: slope lives here because it is behaviour local to this component, with all of its controls co-located** — reached by elimination after three worse homes, not chosen first. And per the extraction reasoning, `OvertoneComponent` was "too macro of a file to handle details like conversions of individual parameters."

**The 2025 four-layer value-domain contract is honoured here, and this is the half that shipped.** That contract specified: presets human-readable; **slider draw value normalized and passed through the slope function**; parameters 0..1 (the DSP and DAW-automation standard); human-readable values shown by a dedicated readout element, explicitly *not* by the sliders. The slider↔APVTS half is implemented exactly as written — de-slope on the way to the parameter, slope on the way back, in component logic rather than in a `LookAndFeel`. *(The preset half of that contract has since diverged — see [`docs/human-documentation/src/Core/Serialization/PresetSerializer.md`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md).)*

**Three things did not survive the extraction:** the per-harmonic `harmonic_switches` buttons (never built; intended as mute toggles, killed on space cost — see [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md)), the `SliderAttachment` arrays, and the two `LookAndFeel` members, deleted at `a0bcf0e` when sliders became self-painting.

**Later fixes worth keeping:**
- **`a7d2200`** — the control bar's layout was corrected from a two-way half-split to a four-way quarter-split, and the slope functions were made `static` during a clang-tidy pass.
- **`717ba34`** — a **crash on window resize**. `repositionViewport()` called `jlimit(0, contentWidth - viewWidth, x)`, whose range **inverts** when the content panel is narrower than the viewport (reachable when zoomed far out on a wide window). `jlimit`'s precondition is only a `jassert`, so this was a silent no-op in a normal run but a fatal exit under an attached debugger. The `jmax(0, ...)` guard is still in the code. *General rule that came out of it: a runtime-computed `jlimit` range needs the guard; a fixed literal range does not.*
- **`3aabe4f`/`8c07679`** — migrated onto [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) and made unconditionally resizable, so it could be the flexible member of `OvertoneComponent`'s row.

### It was the last Unit without a config, and stayed that way for a month (fixed 2026-07-26)

Until 2026-07-26 there was no `HarmonicEditorConfig` and no `ConfigKeys::` argument in the constructor — unlike [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) and [`PresetBrowserComponent`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md) — with ten authored values in a private `Layout` struct instead. **Confirmed an oversight, and the cause was geography, not judgement:** this file was extracted on 2026-06-25, days before the config system arrived (`c4901a0`, `a7d2200`), and every conversion pass afterwards was scoped to `Graphics/`, which it had just left.

**Why it went unnoticed for a month, which is the part that generalizes:** the console/live-editing system does not exist yet, so a missing config has **no symptom at all** at runtime. Nothing exercises configs, so nothing could fail. **Config coverage therefore has to be checked structurally rather than discovered through use** — the structural audit that finally caught this had to be explicitly widened past `Graphics/` to see it, and a folder-scoped audit would have missed it a second time.

**Six of the ten values graduated, not all ten** — the config carries `zoomMin`/`zoomMax`/`zoomDefault`, `slopeStep`/`slopeDefault` and `snapAmount`; see [`HarmonicEditorConfig`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md) for what was left out and why. Two smaller things changed with it: **the slope slider gained a double-click reset** it had never had (zoom always had one, and the reset target is the default already being named, so it needed no new value), and **the two `static` slope helpers gained a `snapAmount` parameter** — a static has no instance whose config it could read, and keeping them static is what lets the listener lambda call them.

**Both border bugs were fixed 2026-08-08 (Chapter 6.7), and they had one structural cause.** The border
was drawn by a `PanelComponent` (`harmonic_border_panel`) whose rectangle was never the widget's own
rectangle, and the scrollable content was a *second* `PanelComponent` drawing a frame nobody wanted.

- **The border didn't cover the control bar** because `resized()` sliced the control bar and gap off the
  bottom *before* anything received bounds, and the border panel was then positioned inside
  `repositionViewport()` to whatever was left. The control bar sat outside every bordered region. The fix
  inverts the order: the border panel takes `getLocalBounds()` **first**, and the slicing happens
  afterwards for the viewport only. `repositionViewport()` no longer positions the border panel at all —
  framing the widget is `resized()`'s job, and that method's job is the scrollable region.
- **The "pixel lost on scroll" was never the border.** `harmonic_content_panel` painted its own background
  and 1px outline around the *content* bounds. At rest that inner line sat directly behind the border
  panel's `.reduced(1)` viewport edge and read as one continuous frame; scroll away from `x=0` and the
  inner line scrolled off with the content while the real border, a non-scrolling ancestor, stayed put.
  What vanished was the redundant duplicate. Fixed by pointing `HarmonicContentPanel`'s background and
  outline at `ColorManager::Transparent` — `PanelComponent::paint()` already skips a transparent outline
  outright, and a transparent fill is a no-op, so the border panel behind shows through.
- **The viewport's inset now derives from the border panel rather than restating it (2026-08-20).**
  `repositionViewport()` insetted by a literal `1`, duplicating [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md)'s
  outline width; it now calls that panel's `getOutlineWidth()`. Nothing moves — same number, different
  source — but restyling the panel's outline now carries the viewport with it. **Not a box-model change:**
  this is a *stroke-derived* inset, not authored spacing, so under the 2026-08-07 criterion it has to
  track the outline rather than live beside it in an `EdgeConfig`.
- **Why restyle rather than swap in a plain `juce::Component`** (the developer's call): the smaller diff
  keeps the key, its config and its screenshot entry alive. The cost is a `PanelComponent` that draws
  nothing, which could read as an oversight later — so it is stated here and in `ConfigFactory.cpp`, and
  its screenshot baseline is now a deliberate assertion that the panel stays invisible.
- **The bugs were invisible to the test suite, and that was the real gap.** `HarmonicBorderPanel` and
  `HarmonicContentPanel` each had a passing screenshot baseline the whole time — a per-key baseline tests
  a component's own `paint()`, never how a parent arranges it. `HarmonicEditor` gained its own composite
  entry in the same commit.
- **Not covered by any automated check: the scroll behaviour itself.** Screenshots are idle-state, so the
  fix's central claim — that the frame stays continuous *while scrolling* — rests on the structural
  argument above plus a manual drag check, not on a test.


**The control bar and the label font were both fixed 2026-08-08 (Chapter 6.1).**

**(a) The bar had been dividing its width by four while only ever slicing two zones**, silently
abandoning its right-hand half, and each label took a fixed `zone/4` with no relation to its text — so
"Zoom:" and "Slope:" ellipsized once the window shrank enough. Now the bar splits in two (there are two
zones), and `controlLabelWidth()` measures the text: preferred `zone/4`, floored at the measured width,
capped at `zone/2` so the paired slider always keeps half. The measurement mirrors what `juce::Label`
does internally in `attachToComponent()` — look-and-feel label font plus its border — so the two cannot
disagree about how wide the text is. **Note `juce::Font::getStringWidth` is deprecated in JUCE 8**, which
the plan's suggested fix had named; `juce::GlyphArrangement::getStringWidthInt` is the current call.

**(b) `harmonicTextScale` is deleted, and the replacement is structural rather than a better constant.**
The font had been `0.561 × columnWidth` drawn into a strip whose height never changed — two quantities
scaling independently, guaranteed to collide at the top of the zoom range. `harmonicLabelFontHeight()`
derives the font from the strip instead (its height minus the label's own border), so **overflow is
impossible by construction at any zoom**, which is why `maxZoom` stayed at 40 rather than being narrowed
to buy the old mechanism room. Same principle as
[`BaseComponent::resolveTextHeight()`](docs/human-documentation/src/Graphics/Components/BaseComponent.md), and the
same height-only rule: fitting to width would resize a label as its own number gained a digit.

**Why the helper could not simply be called.** `resolveTextHeight()` caps against *the calling
component's* content box, and these labels are plain `juce::Label` children of the content panel — they
have no content box of their own, and `HarmonicEditor`'s own box is the whole editor. So the principle
transferred; the call did not.

**The visible effect is smaller than the numbers suggest, and worth knowing.** Default zoom is 15, so the
old font was `0.561 × 15 ≈ 8.4px` and the new one is 14px — but `juce::Label` renders through
`drawFittedText`, which was already shrinking the text to fit a box only `columnWidth + 6` wide. The
labels therefore look much as they did; what changed is that they can no longer bleed into the phase-slider
row at high zoom. **The screenshot diff for this commit is almost entirely the control bar.**

**A side effect: the bare `3`/`6` literals in the label's `setBounds` became `harmonicLabelInflation`.**
The font is now derived from that number, so leaving it as an unnamed literal would have hidden the input
to a size calculation.

**The control bar was given breathing room on 2026-08-08, at the developer's request.** It had been laid
out edge to edge: flush against the editor's bottom outline, flush against the left and right, and with
its four elements (two labels, two sliders) touching each other. `controlBarInset` now holds it clear of
the border on three sides — the top is already handled by `controlGap` — and `controlElementGap`
separates the elements from each other by the same amount, so the row is evenly spaced throughout.

**The gap is taken out of the viewport, not out of the widget.** Insetting the bar means
`repositionViewport()` receives four fewer pixels, which shrinks `heightSlider` and shifts the label
strip and phase row with it — so a four-pixel change repaints most of the component. That is the correct
trade: the editor's overall size is its host's decision, so internal spacing has to come from internal
content.

**Both values live in `Layout`, not in [`HarmonicEditorConfig`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md).**
That follows the boundary `Layout`'s own comment states: geometry stays here, and only what is worth
editing live (zoom, slope, snap) goes in the config. Spacing is geometry.

**The two zones are split from the width *minus* one gap, and the slope zone takes the remainder** rather
than a second `removeFromLeft`. Integer division would otherwise leave a stray column unused at the right
edge on odd widths, which is the same class of quiet waste the halved-instead-of-quartered bar had.

### The harmonic count arrives as a scrim, not as a rebuild (2026-09-11)

**The editor built all 512 bars and knew nothing about the count, so a patch sounding twenty harmonics looked identical to one sounding all of them.** `paintOverChildren()` now washes everything past `harmonicCount`, because the bars are real child components and a wash drawn in `paint()` would be covered by every one of them.

**A washed bar takes no input either, and `setEnabled(false)` alone does not deliver that.** JUCE delivers mouse events to a disabled component and only `juce::Slider`'s own handlers check `isEnabled()`, while these bars override `mouseDown()`/`mouseDrag()` without that guard — so `setInterceptsMouseClicks(false, false)` is what actually closes the drag and the typed-entry popup. *The bars stayed editable as first built, on the reasoning that a spectrum could be shaped above the count and then heard by raising it; the developer reversed that on looking at it — the wash and the input path have to agree.*

*Rejected: hiding the bars above the count.* It changes the scroll range, so lowering the count yanks the view to an unrelated part of the series.

*Rejected: a dim state on `BoxSliderVerticalComponent`.* It puts a truncation concept into a general-purpose widget that has no business knowing what a harmonic is; the editor washing its own band keeps that knowledge where it belongs.

**It still holds no `ParameterRegistry`, and that is the deliberate result of the 2026-08-28 migration rather than an incidental tidy-up.** `OvertoneComponent` holds the registry and pushes the number in through `setHarmonicCount()`.

**`setHarmonicCount()` repaints only on a change, and clamps rather than rejects.** The owner polls it at 15 Hz whether the value moved or not, and the count arrives from a host parameter that a preset written by another build is not obliged to keep in range.

**The scrim covers the viewport's visible band, not its scrollbar.** The scrollbar is chrome — the count truncates the spectrum, not the way it is scrolled through — which is why `getScrimBounds()` is taken from `getMaximumVisibleWidth()`/`getMaximumVisibleHeight()` rather than from the viewport's bounds.

**`HarmonicEditor_Truncated` is the baseline that can see any of it.** The existing editor entries render at the full count, where the scrim is empty by contract.

## Open questions / friction with Plugin-vision

- **The five remaining `Layout` values have not been ruled on.** `controlBarHeight`, `controlGap`, `contentPadding`, `labelHeight` and `textWidthThreshold` were *proposed* as config material in a 2026-07-17 pass but never actually decided, and they stayed in `Layout` when the interaction values graduated on 2026-07-26. The criterion when they are decided is the same one used for the six that moved: "might stay as hard coded values not to be edited via the live UI editing system later" — config-worthiness is per value, by whether it should be live-editable.
- ~~**⚠ `harmonicTextScale = 0.561f` is temporary and disowned.**~~ **Resolved 2026-08-08 — the field is deleted, not retuned.** The disowned mechanism is gone: the label font is derived from the label strip's own height instead of from the column width, so the two can no longer scale independently. See History.
- ~~**Chapter 6.1(a)** — the control bar wastes half its width and ellipsizes its labels.~~ **Fixed 2026-08-08 — see History.**
- ~~**Chapter 6.7** — the outline doesn't cover the control bar, and drops a pixel on scroll.~~ **Fixed 2026-08-08 — see History.**
- **512 live `juce::Slider` children exist at all times**, plus 512 labels, whether visible or not. Nothing virtualizes them. Related in kind to the un-virtualized preset menu flagged in Chapter 6.4(b).
- **Per-harmonic mute** would return here as a **right-click menu action** if wanted — see [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).

## Reference

Every member of `HarmonicEditor`, one line each, grouped by role.

**Lifecycle and JUCE overrides**
- `HarmonicEditor(ConfigKeys::HarmonicEditorType, DomainStateRegistry&, DomainStateWatcher&)` — resolves its config and both arrays' handles, then builds the border panel, viewport and content panel, calls `createControls()`, seeds both banks from storage and registers one watch per array. Gained the key on 2026-07-26, the two domain-state references on 2026-08-28, and **lost its `ParameterRegistry&` the same day** — nothing here reads a host parameter any more (see History).
- `~HarmonicEditor() override` — `unwatchAll(this)`, and nothing else. Both watches go in one call, which is what keying them by owner is for.
- `void paint(juce::Graphics&) override` — fills with `ColorManager::Background_2`.
- `void resized() override` — slices the control bar and gap off the bottom, positions the viewport, lays out every harmonic's volume slider, phase slider and label against the viewport's actual visible height, then splits the control bar into zoom and slope zones.
- *No `getFixedWidth()`/`getFixedHeight()` overrides* — `BaseComponent`'s `std::nullopt` default already makes it unconditionally flexible, which is what its row slot needs.

**The slope transform** *(private, static)*
- `float calculateSlopedSliderValue(double, int, double, float snapAmount, bool snapToHalf = true)` — parameter → display; blends linear and relative-to-default by `slopeAmount`, snapping to 0.5 only at slope 1.0.
- `float calculateInverseSlopedSliderValue(double, int, double, float snapAmount, bool snapToHalf = true)` — display → parameter; the inverse, pivoting on the slope-interpolated default.
- Both take `snapAmount` as an argument rather than reading it off the config, because both are `static` and so have no instance to read one from. Staying static is deliberate: it is what lets the `parameterChanged` lambda call them.

**Other private helpers**
- `void createControls()` — constructs all 1536 harmonic children, builds an editable per bar, wires drag-scroll suspension and the value-change lambdas, and builds the zoom/slope controls. It registers no listeners at all now. It no longer seeds a volume bar's value or reset target either: `refreshVolumeBarsFromState()` sets both from storage once the bank exists, and is the only thing that can also apply the slope. A **phase** bar's reset target *is* still authored here, because phase is untransformed and nothing can move it.
- `void refreshVolumeBarsFromState()` — rewrites every volume bar's displayed value and double-click target from domain state, applying the slope transform. Early-returns while `refreshSuspended`. Called by the volume watch, by the slope slider, and once at construction.
- `void refreshPhaseBarsFromState()` — rewrites every phase bar's displayed value from domain state. No slope, no snap, no reset target. Same guard. Called by the phase watch and at construction.
- `void refreshBarsFromState()` — both of the above. What the end of a drag calls, since one drag suspends both banks.
- `void repositionViewport(juce::Rectangle<int>)` — preserves scroll position by centre-fraction across a zoom change, pinning to 0 when anchored left. Guards `jlimit`'s upper bound with `jmax(0, …)`.

**Authored constants** *(private)*
- `struct Layout` — `controlBarHeight=12`, `controlGap=4`, `contentPadding=2`, `labelHeight=14`, `textWidthThreshold=12`, `controlBarInset=4`, `controlElementGap=4`, `harmonicLabelInflation=3`. **Geometry only** since 2026-07-26; the zoom/slope/snap values it used to also hold now live in the config. `harmonicTextScale` was removed 2026-08-08 and replaced by `harmonicLabelInflation`, which had been the bare literals `3`/`6` in `resized()`; `controlBarInset`/`controlElementGap` were added the same day.
- `static constexpr Layout layout`.

**Private fields**
- `const HarmonicEditorConfig& config`
- `DomainStateRegistry& domainState`, `DomainStateWatcher& watcher` — the only two things this component is wired to. There is no `ParameterRegistry&` any more.
- `DomainStateRegistry::Handle volumeHandle`, `phaseHandle` — the two arrays' entries, resolved once. One handle per bank for all 512 bars.
- `bool refreshSuspended` — true for the duration of a bar drag on either bank; the whole reason both refreshes have a guard.
- `harmonic_border_panel`, `harmonic_viewport`, `harmonic_content_panel` — the scrolling frame. **They are nested, not siblings**: the viewport is a child of the border panel (`createControls()`), and the content panel is the viewport's viewed component. The border panel spans the editor's **full** bounds including the control bar, so it and the viewport share a coordinate space; the control widgets are siblings of the border panel added after it, so they paint over its background.
- `harmonic_volume_editables[]`, `harmonic_phase_editables[]` — two `Constants::harmonicAmount`-sized arrays of owned editables, one per bar, published to the bars for typed entry only. Declared before the bar arrays so they outlive them. Both are [`DomainStateEditableParameter`](docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md) as of 2026-08-28 — they briefly held different types, volume's having moved a commit before phase's, which was the migration visible in two lines.
- `harmonic_volumes[]`, `harmonic_phases[]`, `harmonic_labels[]` — three `Constants::harmonicAmount`-sized arrays of owned children.
- `zoomLabel`, `zoomSlider`, `slopeLabel`, `slopeSlider` — the control bar.
- `int harmonicSliderWidth` — current pixel width per harmonic column, driven by the zoom slider.
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EditableParameter.h`](src/Core/Parameters/EditableParameter.h)
- [`src/Core/Parameters/DomainStateEditableParameter.h`](src/Core/Parameters/DomainStateEditableParameter.h)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Core/Parameters/DomainStateWatcher.h`](src/Core/Parameters/DomainStateWatcher.h)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Generate/Overtone/Units/HarmonicEditorConfig.h`](src/Generate/Overtone/Units/HarmonicEditorConfig.h)
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Graphics/Units/PresetBrowserComponent.h`](src/Graphics/Units/PresetBrowserComponent.h)
- [`src/Graphics/Units/PresetBrowserComponent.cpp`](src/Graphics/Units/PresetBrowserComponent.cpp)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)

## Keyboard navigation (2026-10-04)

- A navigation level: a bordered section the keyboard steps into with Page Down, its groups flattened into it.
- The level carries a Title Case title, which a screen reader announces as the group's name.
