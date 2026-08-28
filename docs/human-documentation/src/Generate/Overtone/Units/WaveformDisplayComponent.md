# WaveformDisplayComponent.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- Its own config: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md).
- The arithmetic it draws, and where the FFT reasoning lives: [`docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md).
- The row that owns it, and the placeholder it replaced: [`docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md).
- The block beside it whose shape it copies: [`docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md).
- The counters it polls: [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md), [`docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md).
- The other component that draws a line from a shared function: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md).
- [`docs/conventions.md`](docs/conventions.md) — the box model the padding comes from, and the config/key/factory triple.

## Role
The generator row's third block: one cycle of the waveform the harmonic arrays currently describe, drawn on a phase axis, at one of two vertical scales. The row's second flexible member.

## Design reasoning

**It is the plugin's first purely read-only block, and that is the fact worth stating about it.** Every other component bound to state so far also edits that state — the harmonic bank, the output module, the envelope graph, every knob and field. This one resolves two handles, reads through them, and draws. It has one control, and that control changes how the picture is *scaled* rather than what it shows: there is no path from this component to the registry at all. Saying so in the header is deliberate, because a reader arriving from any neighbouring file will otherwise assume a write path exists and go looking for it.

**The axis is phase, not time, and that is what makes the block buildable at all.** One trace is one period of the waveform however fast it is played, so nothing here knows a sample rate, a fundamental frequency, or whether a note is sounding. That is why this view alone of the display's eventual three needs nothing from the audio thread: the other two are measurements, and a measurement needs a lock-free audio-to-UI snapshot path that does not exist and has not been designed. The computed view is a pure function of two arrays, correct before a note has ever been played — and therefore the only one of the three that can carry a screenshot baseline.

**What it draws is computed from the settings, not measured from the sound**, and the gap between those two is a real source of confusion rather than a technicality. It ignores everything downstream of the arrays: the output module's level, mute and polarity, the amplitude envelope, and every modulator. **A patch drawn at full height can be silent.** That is correct for a settings-derived preview, and it is exactly the thing a user will misread once the measured views exist beside it.

**Reconstruction happens on the watch tick, never in `paint()`.** A 2048-point transform in a paint handler would be paid on every resize, every overlapping-window repaint, and every unrelated redraw — none of which mean the data moved. So `refreshCycleFromState()` owns the whole cost and stores both the cycle and its peak; `paint()` does nothing but map stored numbers into a box.

**Two watches, not one.** The volume and phase arrays are two registry entries with two version counters, and either moving on its own makes the picture wrong. Both fire the same refresh, at **divisor 4** (~15 Hz) — the rate the output module's toggles and the harmonic bank both poll at. The fastest thing that moves either array is a dragged harmonic bar, and a quarter of the version reads is what the divisor buys back. Two entries changing in one tick produce two identical refreshes; harmless, and a coalescing the watcher deliberately does not do.

**Seeded before the watches are registered, and that is load-bearing.** A watch never fires on registration — it takes the entry's current version as its starting point and reports the *next* change. Without the explicit seed, an editor reopened over an edited patch would come up drawing the sawtooth it opened on, and every editor reopen is exactly that case. This is the same trap the output module's toggles hit, in the same shape.

**The peak is stored beside the cycle rather than recomputed per paint**, for the same reason the cycle is: it is a property of the data, and the data only changes when the watcher says so.

**Two scale modes, and the design is in what each one refuses to tell you.** Normalised divides by the current cycle's own peak, so shape is readable at any level — and two patches at different levels draw identically. Absolute divides by a fixed reference chosen so the default sawtooth fills the view exactly, so level becomes comparable between patches: halving harmonic 1 makes the trace visibly smaller, because it is. Neither is sufficient alone, which is why there are two.

*Rejected:* **a single fixed ±1 axis**, because the default patch overflows it and the plugin would open showing a squared-off trace clipped against both edges. *Rejected:* **normalise-only**, because it cannot show that one patch is louder than another, which is a thing a synth's waveform view is expected to say.

**Absolute mode's reference is computed, never authored**, and this is the part most worth preserving. "The default sawtooth fills the view exactly" is made true by construction: the constructor reconstructs the *declared* defaults — `DomainStateConfigs::harmonicVolumeDefault()` and `harmonicPhaseDefault()` over all 512 elements — and takes that cycle's peak. An authored magic number would be a second copy of a fact the defaults already own, and would silently stop being true the day the default saw changes. It costs one extra transform, once, at construction.

**And the authored number would have been wrong on the first attempt.** The plan estimated the default saw's peak at "around 2.47", reasoning from the `0.67/n` amplitude series. Measured, it is **1.2387** — because `harmonicPhaseDefault` alternates 0.5 and 0.0 across elements *specifically* to keep the default patch's crest factor low, which its own doc comment says and which the estimate did not carry through. The conclusion held (1.24 still overflows a ±1 axis) but the reason was off by half. The general point: the default patch's peak is a **phase** property, not an amplitude one.

**Absolute mode deliberately does not clamp.** A patch louder than the reference is drawn overflowing the box, because that overflow *is* the information the mode exists to give — clamping would turn "this is louder than the default" back into the thing normalised already fails to say. Clipping the trace to the content box is what keeps that overflow off the block's neighbours in the row, and in absolute mode that clip is load-bearing rather than defensive.

**Overflow is a normal sight, not an edge case.** Five harmonics at 1.0, 0.5, 0.33, 0.25 and 0.20 peak at 2.18 — 1.76x the 512-partial default — because they are close enough to phase-aligned and the default is deliberately not. A handful of near-aligned partials beats all 512 defaults easily.

**A silent patch draws a flat centre line rather than dividing by zero.** The guard is a positive divisor, not a special case in the drawing: for an all-zero cycle *any* positive divisor produces the same flat line, so the `1.0f` fallback is a placeholder for a number that cannot matter rather than a fallback scale. It sits *after* the mode branch, so one check covers both modes.

**The mode lives behind an icon button opening a menu, and the affordance is over-built for today on purpose.** One binary option does not need a menu. It is built anyway so the block's chrome is settled once and can absorb the view selector when the measured views arrive. **This is deliberately the bet that was declined about the selector itself**: a menu *host* is view-agnostic, where a three-entry view selector would have had to name two views that do not exist. *Rejected:* clicking the trace to toggle (no new chrome, but a hidden gesture with no room to grow) and a NORM/ABS button pair (visible, and matching the output module's toggles, but it does not scale past three or four options and spends horizontal space the view selector will want).

**The menu's content is a `Scale` folder, not two loose leaves**, even though Scale is the only group today. A menu whose first entries are ungrouped gains a level the day a second group appears, which moves every existing row; starting one level down means the measured-view group can be added beside Scale without touching it.

**Leaf ids are stable strings, never row positions.** `scale.normalised` and `scale.absolute` keep meaning what they mean when a group is added above them. An id the handler does not recognise is ignored rather than defaulted to a mode — a menu gaining an entry nobody wired up should do nothing, not change the picture.

**The selected id is pushed on every open rather than kept in sync from every writer.** That is the one moment the list needs it, so no path can change the mode without the next opening showing the tick against the right row. Same rule [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md) follows, for the same reason.

**The list is anchored on the button, not on the block**, so it opens beneath the thing that was clicked. `showFor()` handles reparenting onto the top-level component, positioning and outside-click dismissal, so none of that is rebuilt here — and it **refuses outright when the anchor has no parent**, which is the state during construction and in the headless screenshot harness. That refusal is why `setScaleMode()` is public: it is the only way to pose a mode in a test.

**The scale mode is session-local, not persisted.** Confirmed with the developer on 2026-08-29 rather than assumed. `UserSettingsManager` exists and would make it stick the way editor size does; nothing said it should, and the plan's own tiebreak was to leave it session-local and record the question. It also keeps the block honest as a screenshot subject — a persisted mode is state a headless render would have to pose. Cheap to change later; nothing in the current design blocks it. *Also rejected:* making it preset state, which would give this block a write path to the registry and cost it the read-only property its header states.

**The options button sits top-right against the border box, not the content box**, so it lives inside the padding band held off the frame only by its own margin. The padding exists to keep a full-amplitude peak from being clipped; the button is not part of the trace, so there is nothing for it to be held clear of. That is the same placement and the same argument as the envelope graph's fit button — but unlike that one, this corner is **not** dead space: a waveform reaches every corner, so the button does overlap the trace. It is 18px against that button's 27 for exactly that reason: it is opened rarely and sits over a picture, so it is sized to stay out of the way rather than to invite a click.

**The trace is drawn with one point past the cycle's last sample, wrapping to its first.** A cycle is periodic, so sample N is sample 0; drawing it is what lands the trace exactly on the right edge of the content box instead of stopping one sample short and leaving a visible notch.

**All 2048 points are drawn into a box a few hundred pixels wide, and that was not optimised.** Decimating to one point per pixel column is the obvious saving and would be easy; it was left undone because nothing has measured that it is needed, and the plan's instruction was explicitly to measure before optimising. Recorded here so the next reader knows it is a deliberate non-decision rather than an oversight.

**It is a `PanelComponent` holding its panel key as a child key, not a `BaseComponent` with its own background.** This is the shape [`OutputSectionComponent`](docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md) established the day before, and choosing it over the `AhdsrGraphComponent` shape — a `BaseComponent` that resolves and paints its own background, outline and padding — has one concrete consequence: **the background, outline, padding and per-axis flexibility live in exactly one place**, the `PanelConfig` the panel key resolves. `paint()` chains `PanelComponent::paint(g)` for the frame and only draws the trace itself. The rejected alternative would have restated all four on this block's own config, where a second copy could disagree with the panel's and the loser would lose silently, because nothing would read it.

**It does NOT override `getFixedWidth()`/`getFixedHeight()`.** Both come from that same `PanelConfig`, which `PanelComponent` already forwards. It keeps the placeholder's both-axes-flex declaration exactly, so it still splits the generator row's remainder evenly with the harmonic editor and `layoutRow()`'s fixed/flexible mix is unchanged by the swap.

**The panel gained a padding band that the placeholder did not have.** In normalised mode the trace touches the top and bottom of the content box exactly, so with no padding a full-amplitude sample would be stroked half outside the border. Six pixels, for the same reason the envelope graph carries a padding band.

**The padding is registered on the `PanelConfig`, not on this block's own config**, and that is a deliberate divergence from what the neighbouring module does. `OutputSectionConfig` carries an `OutputSectionComponent_Padding` key that **nothing ever reads**: `PanelComponent::getPaddingKey()` forwards the *PanelConfig's* key, which is `std::nullopt` for that panel, so the module's authored 8px inset has never been applied. Putting this block's padding where the base class actually looks for it is what avoids repeating that.

**`paint()` clamps to `getContentTop()` even though this panel is headerless.** The clamp is a no-op today. It is there so that giving the block a header later cannot quietly draw the trace behind it.

**The clip to the content box is a guard against a future mode, not a routine part of drawing.** Nothing in normalised mode can overflow — the divisor is the cycle's own peak. An absolute scale mode is precisely the thing that can, and clipping now means adding it does not also mean discovering that the trace paints over its neighbours.

**`unwatchAll(this)` in the destructor is required, not tidy.** The watcher belongs to the editor and outlives every block, so a watch left registered would call into a destroyed object on the next tick — and nothing about that is visible until it crashes.

**The active count comes from the volume entry alone.** A phase with no volume is silent, so asking both entries and taking the smaller would answer the same question twice. Nothing narrows the arrays today, so this reads 512 every time; it is there so the block does not have to change when a harmonic-count control lands.

## Testing

Four screenshot baselines: two patches by two scale modes, and every pairing in that grid earns its place.

- **The default sawtooth, normalised** — what the plugin opens on. A smooth ramp whose partials all fall off together, complete with the visible Gibbs overshoot 512 partials produce at the discontinuity.
- **A sparse patch, normalised** — five partials at unrelated levels and phases, with the other 507 silenced. The saw is exactly the shape a bin-mapping error is hardest to see in: move every partial up one harmonic and it is still a ramp. Here the shape depends on *which* partials are present, so the same error is unmissable.
- **The default sawtooth, absolute** — the mode's headline claim made checkable. It comes back **pixel-identical** to the normalised frame, which is that claim holding exactly rather than approximately.
- **The sparse patch, absolute** — the one frame where the two modes visibly disagree. It overflows and is clipped, because five near-aligned partials peak 1.76x the default.

**The third of those cannot test what it was added for, and the fourth is why it exists.** A frame that is pixel-identical to another frame would also pass if absolute mode silently fell back to normalised — it proves the reference is right and proves nothing about the branch that selects it. The informative frame is the one where the modes *differ*, not the one where the new mode's headline claim is demonstrated. Both are kept: one pins the reference, the other pins the branch.

This is also the plugin's first baseline of a picture **computed from state** rather than of controls displaying it, which is what makes the set worth having at all: a sign flip, a scaling error or an off-by-one in the reconstruction all still produce a plausible-looking waveform, and only a pixel comparison against an approved frame would notice.

The two sparse-patch entries share one `poseSparseHarmonicPatch()` helper, and that sharing is required rather than tidy: they exist to be compared against each other, so posing the patch twice would make the comparison depend on two copies staying identical. It writes into the registry **before construction** and is picked up by the seed the constructor performs — the same route the output module's engaged-toggles entry uses, since neither block vends an accessor. It therefore **leaves non-default harmonic state behind**, so any entry added after those two that reads the harmonic arrays has to pose its own defaults first.

**Nothing photographs the menu open**, and nothing can: `showFor()` refuses an anchor with no parent, and a headless render never gives one. The button itself is in all four frames; the list is in none.

## History & evolution

**Created 2026-08-28**, replacing the outline-only `PanelComponent` placeholder that had stood in the generator row since 2026-07-12 — the last of the two placeholders, the fixed-width one having become the output module the day before. What it stands in for was specified in 2025, in the old repository's architecture vault: "a harmonic editor **and a wavecycle display** similar to a wavetable display but without the ability to show changes over time due to non harmonic frequency values."

**The panel's colours took the same transition the output module's took.** Both were `Transparent`-filled, `Color_1`-outlined placeholders, distinguished by outline colour so the two dummy panels read apart from each other while resizing. Becoming real means taking the oscillator panel's own fill and the shared `Foreground_2` outline, so the block reads as part of the generator's surface with its trace drawn on top rather than as a tile floating on it.

**The trace is `Color_1`, the same accent the envelope curve is drawn in.** Both are the one line their widget exists to show, and a reader moving between the two blocks should not have to re-learn which colour means "the thing you are editing".

**The first chapter deliberately shipped normalised mode alone**, with the second scale mode and the affordance that picks between them held back, so that its baseline was about the *trace* and nothing else — and so a later screenshot diff could say whether the arithmetic or the chrome had moved. It did exactly that: adding the button on 2026-08-29 moved 0.18% of both existing frames and nothing else, which is the button and only the button.

**The options button's glyph was verified rather than assumed.** No codepoint map ships with the vendored Phosphor font, so the caret-down codepoint (`0xE136`) was a guess extrapolated from the preset browser's caret-left (`0xE138`) and caret-right (`0xE13A`). It was confirmed by rendering the frame and magnifying the corner before the baseline was approved — a wrong guess renders as a different glyph or as nothing at all, and either would have been approved into a baseline unnoticed.

## Open questions / friction with Plugin-vision

- **Two of the display's three views are missing**, and both are blocked on the lock-free audio-to-UI snapshot path that has not been designed. Nothing about them is settled beyond that this block will host them.
- **The menu hosts one binary option**, which is over-built for today by construction and the accepted cost of settling the chrome once. If the measured views end up wanting a different affordance entirely, this is the piece to revisit.
- **The scale mode does not persist.** Settled as session-local on 2026-08-29; `UserSettingsManager` would make it stick if that ever turns out to be wanted.
- **The harmonic ratio array is not honoured**, because the reconstruction places every partial at an integer bin. Nothing can write a non-integer ratio today, so the picture is currently exact; the remap insert is what ends that.
- **The 2048-point path is rebuilt on every paint** and has never been measured. See above — a non-decision, not an oversight.
- **It is per-oscillator in name only**, the same way the output module is: one oscillator, one key, one set of arrays.

## Reference

**Construction**
- `WaveformDisplayComponent(ConfigKeys::WaveformDisplayType key, DomainStateRegistry&, DomainStateWatcher&)` — resolves the config, passes `getPanelKey()` up to `PanelComponent`, resolves the volume and phase handles, seeds the first cycle, and registers both watches at divisor 4. Asserts if either entry is missing. Both references must outlive the component.
- `~WaveformDisplayComponent()` — calls `watcher.unwatchAll(this)`. Required: the watcher outlives this component.

**Scale**
- `enum class ScaleMode { Normalised, Absolute }` — how the trace's vertical extent is decided.
- `ScaleMode getScaleMode() const` / `void setScaleMode(ScaleMode)` — public so a test can pose a mode without driving the menu, which a headless harness cannot open. The setter repaints and reconstructs nothing: only the divisor changed. Silent when the mode is already the one asked for.

**Drawing**
- `void paint(juce::Graphics&) override` — chains `PanelComponent::paint()` for the frame, then strokes the stored cycle across `getContentBounds()`, vertically centred, divided by the cycle's own peak or by `absoluteReference` depending on the mode.
- `void resized() override` — places the options button top-right against the border box, then chains `PanelComponent::resized()` last.

**Private**
- `void refreshCycleFromState()` — reads both arrays, reconstructs into `cycle`, recomputes `cyclePeak`, repaints. The whole cost of a refresh. Called from the watcher, plus once at construction.
- `void toggleOptionsMenu()` — pushes the selected id, then opens the list anchored on the button, or hides it if already open.
- `std::vector<MenuNode> buildMenuNodes() const` — a `Scale` folder holding the two mode leaves.
- `WaveformReconstruction::Cycle cycle` / `float cyclePeak` — recomputed only on a watch tick.
- `float absoluteReference` — the peak of the cycle the declared defaults produce. Computed once at construction; never changes.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.h`](src/Generate/Overtone/Units/WaveformDisplayComponent.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.cpp`](src/Generate/Overtone/Units/WaveformDisplayComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/WaveformDisplayConfig.h`](src/Generate/Overtone/Units/WaveformDisplayConfig.h)
- [`src/Generate/Overtone/WaveformReconstruction.h`](src/Generate/Overtone/WaveformReconstruction.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Generate/Overtone/Units/OutputSectionComponent.cpp`](src/Generate/Overtone/Units/OutputSectionComponent.cpp)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)
- [`src/Graphics/Components/Interactive/MenuListComponent.h`](src/Graphics/Components/Interactive/MenuListComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
