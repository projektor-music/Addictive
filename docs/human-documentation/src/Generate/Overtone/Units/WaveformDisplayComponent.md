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
The generator row's third block: one cycle of the waveform the harmonic arrays currently describe, drawn on a phase axis. The row's second flexible member.

## Design reasoning

**It is the plugin's first purely read-only block, and that is the fact worth stating about it.** Every other component bound to state so far also edits that state — the harmonic bank, the output module, the envelope graph, every knob and field. This one has no gesture at all: no click, no drag, no write path to the registry, no `onToggle`. It resolves two handles, reads through them, and draws. Saying so in the header is deliberate, because a reader arriving from any neighbouring file will otherwise assume a write path exists and go looking for it.

**The axis is phase, not time, and that is what makes the block buildable at all.** One trace is one period of the waveform however fast it is played, so nothing here knows a sample rate, a fundamental frequency, or whether a note is sounding. That is why this view alone of the display's eventual three needs nothing from the audio thread: the other two are measurements, and a measurement needs a lock-free audio-to-UI snapshot path that does not exist and has not been designed. The computed view is a pure function of two arrays, correct before a note has ever been played — and therefore the only one of the three that can carry a screenshot baseline.

**What it draws is computed from the settings, not measured from the sound**, and the gap between those two is a real source of confusion rather than a technicality. It ignores everything downstream of the arrays: the output module's level, mute and polarity, the amplitude envelope, and every modulator. **A patch drawn at full height can be silent.** That is correct for a settings-derived preview, and it is exactly the thing a user will misread once the measured views exist beside it.

**Reconstruction happens on the watch tick, never in `paint()`.** A 2048-point transform in a paint handler would be paid on every resize, every overlapping-window repaint, and every unrelated redraw — none of which mean the data moved. So `refreshCycleFromState()` owns the whole cost and stores both the cycle and its peak; `paint()` does nothing but map stored numbers into a box.

**Two watches, not one.** The volume and phase arrays are two registry entries with two version counters, and either moving on its own makes the picture wrong. Both fire the same refresh, at **divisor 4** (~15 Hz) — the rate the output module's toggles and the harmonic bank both poll at. The fastest thing that moves either array is a dragged harmonic bar, and a quarter of the version reads is what the divisor buys back. Two entries changing in one tick produce two identical refreshes; harmless, and a coalescing the watcher deliberately does not do.

**Seeded before the watches are registered, and that is load-bearing.** A watch never fires on registration — it takes the entry's current version as its starting point and reports the *next* change. Without the explicit seed, an editor reopened over an edited patch would come up drawing the sawtooth it opened on, and every editor reopen is exactly that case. This is the same trap the output module's toggles hit, in the same shape.

**The peak is stored beside the cycle rather than recomputed per paint**, for the same reason the cycle is: it is a property of the data, and the data only changes when the watcher says so.

**Normalised scale, chosen over a fixed ±1 axis.** The trace is divided by the current cycle's own peak, so shape is readable at any level. A fixed ±1 axis was rejected because 512 partials at `0.67/n` peak around 2.47 — the plugin would open showing a squared-off trace clipped against both edges. The cost of normalising is that nothing yet shows one patch is louder than another; an absolute mode is the answer to that and is a separate piece of work.

**A silent patch draws a flat centre line rather than dividing by zero.** The guard is a positive divisor, not a special case in the drawing: for an all-zero cycle *any* positive divisor produces the same flat line, so the `1.0f` fallback is a placeholder for a number that cannot matter rather than a fallback scale.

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

Two screenshot baselines, and the pairing is the point:

- **The default sawtooth**, which is what the plugin opens on. It is a smooth ramp whose partials all fall off together, complete with the visible Gibbs overshoot 512 partials produce at the discontinuity.
- **A deliberately lumpy patch** — five partials at unrelated levels and phases, with the other 507 silenced. The saw is exactly the shape a bin-mapping error is hardest to see in: move every partial up one harmonic and it is still a ramp. Here the shape depends on *which* partials are present, so the same error is unmissable.

This is the plugin's first baseline of a picture **computed from state** rather than of controls displaying it, which is what makes it worth having: a sign flip, a scaling error or an off-by-one in the reconstruction all still produce a plausible-looking waveform, and only a pixel comparison against an approved frame would notice.

The posed entry writes into the registry **before construction** and is picked up by the seed the constructor performs — the same route the output module's engaged-toggles entry uses, since neither block vends an accessor. It therefore **leaves non-default harmonic state behind**, so any entry added after it that reads those arrays has to pose its own defaults first.

## History & evolution

**Created 2026-08-28**, replacing the outline-only `PanelComponent` placeholder that had stood in the generator row since 2026-07-12 — the last of the two placeholders, the fixed-width one having become the output module the day before. What it stands in for was specified in 2025, in the old repository's architecture vault: "a harmonic editor **and a wavecycle display** similar to a wavetable display but without the ability to show changes over time due to non harmonic frequency values."

**The panel's colours took the same transition the output module's took.** Both were `Transparent`-filled, `Color_1`-outlined placeholders, distinguished by outline colour so the two dummy panels read apart from each other while resizing. Becoming real means taking the oscillator panel's own fill and the shared `Foreground_2` outline, so the block reads as part of the generator's surface with its trace drawn on top rather than as a tile floating on it.

**The trace is `Color_1`, the same accent the envelope curve is drawn in.** Both are the one line their widget exists to show, and a reader moving between the two blocks should not have to re-learn which colour means "the thing you are editing".

**The chapter deliberately shipped normalised mode alone**, with the second scale mode and the affordance that picks between them held back, so that this baseline is about the *trace* and nothing else — a later screenshot diff can then say whether the arithmetic or the chrome moved.

## Open questions / friction with Plugin-vision

- **Two of the display's three views are missing**, and both are blocked on the lock-free audio-to-UI snapshot path that has not been designed. Nothing about them is settled beyond that this block will host them.
- **Nothing shows that one patch is louder than another.** Normalised mode cannot, by construction. An absolute mode anchored so the default saw fills the view exactly is the intended answer.
- **The harmonic ratio array is not honoured**, because the reconstruction places every partial at an integer bin. Nothing can write a non-integer ratio today, so the picture is currently exact; the remap insert is what ends that.
- **The 2048-point path is rebuilt on every paint** and has never been measured. See above — a non-decision, not an oversight.
- **It is per-oscillator in name only**, the same way the output module is: one oscillator, one key, one set of arrays.

## Reference

**Construction**
- `WaveformDisplayComponent(ConfigKeys::WaveformDisplayType key, DomainStateRegistry&, DomainStateWatcher&)` — resolves the config, passes `getPanelKey()` up to `PanelComponent`, resolves the volume and phase handles, seeds the first cycle, and registers both watches at divisor 4. Asserts if either entry is missing. Both references must outlive the component.
- `~WaveformDisplayComponent()` — calls `watcher.unwatchAll(this)`. Required: the watcher outlives this component.

**Drawing**
- `void paint(juce::Graphics&) override` — chains `PanelComponent::paint()` for the frame, then strokes the stored cycle across `getContentBounds()`, vertically centred, divided by the stored peak.

**Private**
- `void refreshCycleFromState()` — reads both arrays, reconstructs into `cycle`, recomputes `cyclePeak`, repaints. The whole cost of a refresh. Called from the watcher, plus once at construction.
- `WaveformReconstruction::Cycle cycle` / `float cyclePeak` — recomputed only on a watch tick.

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
