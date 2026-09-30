# WaveformComputedViewComponent.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md).
- The base it derives: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md).
- Its own config: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md).
- The host that frames it, owns the menu, and forwards the scale mode: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md).
- The arithmetic it draws, and where the FFT reasoning lives: [`docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md).
- The counters it polls: [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md), [`docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md).
- The other component that draws a line from a shared function: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md).
- [`docs/conventions.md`](docs/conventions.md) — the config/key/factory triple.

## Role
One cycle of the waveform the harmonic arrays currently describe, drawn on a phase axis, at one of two vertical scales. The first of the waveform display's three views, and the only one that needs nothing from the audio thread.

## Design reasoning

**It is the plugin's first purely read-only view, and that is the fact worth stating about it.** Every other component bound to state so far also edits that state — the harmonic bank, the output module, the envelope graph, every knob and field. This one resolves two handles, reads through them, and draws. Its scale mode changes how the picture is *scaled* rather than what it shows: there is no path from this component to the registry at all. Saying so in the header is deliberate, because a reader arriving from any neighbouring file will otherwise assume a write path exists and go looking for it.

**The axis is phase, not time, and that is what makes this view buildable at all.** One trace is one period of the waveform however fast it is played, so nothing here knows a sample rate, a fundamental frequency, or whether a note is sounding. That is why this view alone of the display's eventual three needs nothing from the audio thread: the other two are measurements, and a measurement needs a lock-free audio-to-UI snapshot path. The computed view is a pure function of two arrays, correct before a note has ever been played — and therefore the only one of the three that can carry a screenshot baseline.

**What it draws is computed from the settings, not measured from the sound**, and the gap between those two is a real source of confusion rather than a technicality. It ignores everything downstream of the arrays: the output module's level, mute and polarity, the amplitude envelope, and every modulator. **A patch drawn at full height can be silent.** That is correct for a settings-derived preview, and it is exactly the thing a user will misread once the measured views exist beside it.

**Reconstruction happens on the watch tick, never in `paint()`.** A 2048-point transform in a paint handler would be paid on every resize, every overlapping-window repaint, and every unrelated redraw — none of which mean the data moved. So `refreshCycleFromState()` owns the whole cost and stores both the cycle and its peak; `paint()` does nothing but map stored numbers into a box.

**Two watches, not one.** The volume and phase arrays are two registry entries with two version counters, and either moving on its own makes the picture wrong. Both fire the same refresh, at **divisor 4** (~15 Hz) — the rate the output module's toggles and the harmonic bank both poll at. The fastest thing that moves either array is a dragged harmonic bar, and a quarter of the version reads is what the divisor buys back. Two entries changing in one tick produce two identical refreshes; harmless, and a coalescing the watcher deliberately does not do.

**Seeded before the watches are registered, and that is load-bearing.** A watch never fires on registration — it takes the entry's current version as its starting point and reports the *next* change. Without the explicit seed, an editor reopened over an edited patch would come up drawing the sawtooth it opened on, and every editor reopen is exactly that case. This is the same trap the output module's toggles hit, in the same shape.

**The peak is stored beside the cycle rather than recomputed per paint**, for the same reason the cycle is: it is a property of the data, and the data only changes when the watcher says so.

**`unwatchAll(this)` in the destructor is required, not tidy.** The watcher belongs to the editor and outlives every view, so a watch left registered would call into a destroyed object on the next tick — and nothing about that is visible until it crashes. **The split made this sharper rather than milder**: a view is destroyed when the display switches away from it, which is a far more ordinary event than an editor closing.

**The active count comes from the volume entry alone.** A phase with no volume is silent, so asking both entries and taking the smaller would answer the same question twice. Nothing narrows the arrays today, so this reads 512 every time; it is there so the view does not have to change when a harmonic-count control lands.

### Scale

**Two scale modes, and the design is in what each one refuses to tell you.** Normalised divides by the current cycle's own peak, so shape is readable at any level — and two patches at different levels draw identically. Absolute divides by a fixed reference chosen so the default sawtooth fills the view exactly, so level becomes comparable between patches: halving harmonic 1 makes the trace visibly smaller, because it is. Neither is sufficient alone, which is why there are two.

*Rejected:* **a single fixed ±1 axis**, because the default patch overflows it and the plugin would open showing a squared-off trace clipped against both edges. *Rejected:* **normalise-only**, because it cannot show that one patch is louder than another, which is a thing a synth's waveform view is expected to say.

**Absolute means something different in the measured view, and a reader comparing the two on screen has to know that.** This view's reference is the default sawtooth's peak because what it draws has passed through *nothing* — no envelope, no output module, no modulator — so full scale would be an arbitrary yardstick. [`WaveformMeasuredViewComponent`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md) draws audio that has passed through all of those, so its reference **is** full scale, where clipping becomes visible. Same name, same enum, two references, and neither is wrong for the other's job. The fixed ±1 axis rejected above for this view is exactly what the measured view chose, for the reason that makes it wrong here.

**Absolute mode's reference is computed, never authored**, and this is the part most worth preserving. "The default sawtooth fills the view exactly" is made true by construction: the constructor reconstructs the *declared* defaults — `DomainStateConfigs::harmonicVolumeDefault()` and `harmonicPhaseDefault()` over all 512 elements — and takes that cycle's peak. An authored magic number would be a second copy of a fact the defaults already own, and would silently stop being true the day the default saw changes. It costs one extra transform, once, at construction.

**And the authored number would have been wrong on the first attempt.** The plan estimated the default saw's peak at "around 2.47", reasoning from the `0.67/n` amplitude series. Measured, it is **1.2387** — because `harmonicPhaseDefault` alternates 0.5 and 0.0 across elements *specifically* to keep the default patch's crest factor low, which its own doc comment says and which the estimate did not carry through. The conclusion held (1.24 still overflows a ±1 axis) but the reason was off by half. The general point: the default patch's peak is a **phase** property, not an amplitude one.

**Absolute mode deliberately does not clamp.** A patch louder than the reference is drawn overflowing the box, because that overflow *is* the information the mode exists to give — clamping would turn "this is louder than the default" back into the thing normalised already fails to say.

**Overflow is a normal sight, not an edge case.** Five harmonics at 1.0, 0.5, 0.33, 0.25 and 0.20 peak at 2.18 — 1.76x the 512-partial default — because they are close enough to phase-aligned and the default is deliberately not. A handful of near-aligned partials beats all 512 defaults easily.

**A silent patch draws a flat centre line rather than dividing by zero.** The guard is a positive divisor, not a special case in the drawing: for an all-zero cycle *any* positive divisor produces the same flat line, so the `1.0f` fallback is a placeholder for a number that cannot matter rather than a fallback scale. It sits *after* the mode branch, so one check covers both modes.

**`setScaleMode()` is public because a headless test needs it.** `MenuListComponent::showFor()` refuses an anchor with no parent, which is the state in the screenshot harness — so posing a mode through the menu is impossible there, and this setter is the only route. It repaints and reconstructs nothing: only the divisor changed. It is silent when the mode is already the one asked for.

**The scale mode is session-local, not persisted.** Confirmed with the developer on 2026-08-29 rather than assumed; the reasoning, and the rejected preset-state alternative, are recorded on the host's doc alongside the menu that exposes it.

### Drawing

**It fills the bounds it is handed, edge to edge, and applies no inset of its own.** The padding band that keeps a full-amplitude peak off the frame belongs to the host, which hands this view the content box that padding leaves over. Insetting again here would take it twice — and it would be invisible until someone measured the trace against the frame.

**The trace is drawn with one point past the cycle's last sample, wrapping to its first.** A cycle is periodic, so sample N is sample 0; drawing it is what lands the trace exactly on the right edge of the box instead of stopping one sample short and leaving a visible notch.

**The explicit clip survived the split even though JUCE already clips a child to its bounds.** Before the split the trace was painted by the panel itself across its whole surface, and the clip was the only thing keeping an overflowing absolute-mode trace off the block's neighbours in the row. As a child component that job is now done twice over. It was kept because it is still the thing standing between overflow and the neighbours, and that is too load-bearing to rest on a framework default a caller could switch off with `setPaintingIsUnclipped()`.

**All 2048 points are drawn into a box a few hundred pixels wide, and that was not optimised.** Decimating to one point per pixel column is the obvious saving and would be easy; it was left undone because nothing has measured that it is needed, and the plan's instruction was explicitly to measure before optimising. Recorded here so the next reader knows it is a deliberate non-decision rather than an oversight.

**The harmonic ratio array is not honoured** — the reconstruction places every partial at an integer bin. Nothing can write a non-integer ratio today, so the picture is currently exact; the demo's remapper effect is what ends that.

### The picture is the cooked spectrum, not the drawn one

The view reconstructed from the drawn volume and phase arrays alone, so the three globals the locked
slot applies in `OvertoneEngine::cookHarmonicArrays()` were missing from it: the trace was always
drawn as if every harmonic were sounding at zero phase, and moving Count, Phase or Randomize changed
the sound without changing the picture.

The two the engine applies as a transform are applied here the same way, as two pure statics the
reconstruction is fed through: `silencedAbove()` zeroes every harmonic at or above the count, and
`rotatedBy()` rotates each surviving harmonic by its own integer ratio. They are public because a
pure function expressing a domain relationship is asserted rather than eyeballed, and they are
statics rather than members because the relationship is the engine's, not this component's.

**Randomization is drawn as a band rather than as a rotation, and that is the one place this view
deliberately does not mirror the engine.** The engine draws a fresh roll per note, so any single
rotated trace would be a claim about which note — true for one of them and wrong for every other.
The band is the envelope of every cycle the current depth could produce, sampled at 33 rolls across
the range: odd, so the unrandomised cycle is one of them and the band comes out exactly symmetric
about the trace, and 33 rather than a handful because a coarse sample set shows as scallops along
the band's edge. It is paid only when an input moves, never in `paint()`.

**The peak the trace is scaled against is the band's, not the cycle's.** In normalised mode a band
drawn past the peak it was scaled against would be clipped to the frame with nothing on screen
saying so, so the divisor takes the largest of the cycle and the band's two edges.

### The three globals are polled on a tick, not watched

The harmonic arrays are domain state with version counters, which is what the two existing watches
compare against. The three globals are host parameters and have no such counter, so a third watch
of the same kind is not available — the view registers a tick watch at the same divisor instead and
does the comparison itself, against the three values it last reconstructed from. Reconstructing
unconditionally on every tick would pay for a 2048-point transform, 33 more for the band, at 15 Hz
forever; comparing three floats first is what makes the tick nearly free while nothing is moving.

The three are seeded to −1, a value no parameter can hold, so the first tick always reconstructs
rather than depending on what the constructor happened to read.

## Testing

**It has no screenshot baseline of its own.** The four waveform baselines construct the *host* and photograph what this view draws inside it — the composition, including the padding, the frame and the button over the picture, is what a pixel diff is worth running against. The set and why each of the four frames earns its place are documented on [`WaveformDisplayComponent`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md) → Testing.

**Its arithmetic is tested one level down, not here.** [`WaveformReconstruction`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md) carries eight `juce::UnitTest` cases comparing the transform against direct summation — which is exactly why the reconstruction was a free function before this class existed, and why extracting the view did not need to move any of them.

**Its config round-trips through `ConfigFactory` in `ConfigFactoryTests`**, flipping the trace thickness — this config carries no fixed size, since the view is laid out into whatever content box its host hands it.

## History & evolution

**Created 2026-08-29**, by splitting [`WaveformDisplayComponent`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md) into a host and one view. Nothing in this file is new: the reconstruction, the absolute-mode reference, both scale modes, the two watches and the trace drawing all moved across unchanged, and **all four screenshot baselines came back pixel-identical** with `ScreenshotTestRunner` untouched. That identity was the entire verification of the split.

**Everything above dated 2026-08-28 or 2026-08-29 predates this file and happened inside the block it was cut from.** The block's own history — the placeholder it replaced, the panel's colour transition, the two-chapter build that shipped normalised mode alone — stays on the host's doc, because it is the block's history rather than this view's.

**The trace is `Color_1`, the same accent the envelope curve is drawn in.** Both are the one line their widget exists to show, and a reader moving between the two blocks should not have to re-learn which colour means "the thing you are editing". The key was renamed `WaveformComputedView_Trace` in the split, because a measured view will want its own.

## Open questions / friction with Plugin-vision

- **The harmonic ratio array is not honoured**, because the reconstruction places every partial at an integer bin. Nothing can write a non-integer ratio today, so the picture is currently exact; the remap insert is what ends that.
- **The 2048-point path is rebuilt on every refresh** and has never been measured. See above — a non-decision, not an oversight.
- **The scale mode does not persist.** Settled as session-local on 2026-08-29; `UserSettingsManager` would make it stick if that ever turns out to be wanted.
- **It is per-oscillator in name only**, the same way the output module is: one oscillator, one key, one set of arrays.

## Reference

**Construction**
- `WaveformComputedViewComponent(ConfigKeys::WaveformComputedViewType key, DomainStateRegistry&, DomainStateWatcher&)` — resolves the config, resolves the volume and phase handles, computes `absoluteReference` from the declared defaults, seeds the first cycle, and registers both watches at divisor 4. Asserts if either entry is missing. Both references must outlive the component.
- `~WaveformComputedViewComponent()` — calls `watcher.unwatchAll(this)`. Required: the watcher outlives this component.

**Capabilities** (see [the base class](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md))
- `supportsScaleModes()` → true. `supportsTimeBase()` → **false** — its axis is one period of the waveform however fast it is played, so there is no duration to choose. `getDisplayName()` → `"Computed"`.

**Scale**
- `ScaleMode` is declared on the base, so the two views and the host all name one definition.
- `ScaleMode getScaleMode() const` / `void setScaleMode(ScaleMode)` — public so a test can pose a mode without driving the menu, which a headless harness cannot open. The setter repaints and reconstructs nothing: only the divisor changed. Silent when the mode is already the one asked for.

**Drawing**
- `void paint(juce::Graphics&) override` — strokes the stored cycle across `getLocalBounds()`, vertically centred, divided by the cycle's own peak or by `absoluteReference` depending on the mode. Paints no background: the host's panel is behind it. No `resized()` override — it has no children.

**Private**
- `void refreshCycleFromState()` — reads both arrays, reconstructs into `cycle`, recomputes `cyclePeak`, repaints. The whole cost of a refresh. Called from the watcher, plus once at construction.
- `WaveformReconstruction::Cycle cycle` / `float cyclePeak` — recomputed only on a watch tick.
- `float absoluteReference` — the peak of the cycle the declared defaults produce. Computed once at construction; never changes.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.cpp`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/Views/WaveformViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.cpp`](src/Generate/Overtone/Units/WaveformDisplayComponent.cpp)
- [`src/Generate/Overtone/WaveformReconstruction.h`](src/Generate/Overtone/WaveformReconstruction.h)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Tests/UnitTests/ConfigFactoryTests.cpp`](src/Tests/UnitTests/ConfigFactoryTests.cpp)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)

## The randomization is a trigger window (2026-09-30)

The 33-cycle envelope band is gone: a fixed centre line marks where a cycle is triggered from at zero randomization, and a rectangle around it, half a cycle either side at full depth, shows the window the roll can start from, because the envelope showed how far the trace could move but never where it started.
