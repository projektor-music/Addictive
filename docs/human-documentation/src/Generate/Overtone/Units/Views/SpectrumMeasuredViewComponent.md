# SpectrumMeasuredViewComponent.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md).
- The base it derives, and the capability queries it answers *false* to: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md).
- Its own config: [`docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.md).
- The arithmetic it draws: [`docs/human-documentation/src/Core/Analysis/SpectrumAnalyser.md`](docs/human-documentation/src/Core/Analysis/SpectrumAnalyser.md).
- Where its samples come from: [`docs/human-documentation/src/Core/Analysis/AudioTap.md`](docs/human-documentation/src/Core/Analysis/AudioTap.md).
- The view it is structurally a twin of: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md).
- The block that hosts it: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md).
- [`docs/glossary.md`](docs/glossary.md) — **analyser**, **scope**, **tap**.

## Role
A fixed 20 Hz – 22.5 kHz spectrum analyser over the generator's summed output, on a log frequency axis and a dB vertical one. The display's third and last view.

## Design reasoning

**It is a measurement instrument, not a picture of the generator's data**, and that distinction decides everything about its axis. The load-bearing argument is comparability, in the developer's own words: a standard full-range axis *"allows the user to actually put it into context — it would for example allow them to compare it to a similar scope later in the effects chain and deduce what the effects & mixer in the middle are doing to the sound."* Showing what happens to individual partials in relation to each other is much less interesting than showing the spectrum as a whole.

*Rejected:* a **harmonic-index axis** sharing the harmonic editor's X. It was the recommendation at the time and it is genuinely attractive — the two would stack as input-above / output-below on one aligned axis, and the vision's original wording did say "harmonic spectrum view". **It loses because an index axis cannot be compared with anything else in the plugin.** *Also rejected:* index with every voice overlaid, which is honest only when every voice is at one pitch.

**The axis stays fixed even where the sample rate cannot reach the top of it.** At 44.1 kHz everything above 22.05 kHz is unreachable, and that sliver simply reads empty. **An axis that changed width with the host's rate would defeat the comparability the view exists for**, so this is stated in the header rather than hidden — otherwise it looks like a bug rather than the consequence of a decision.

**There is no computed spectrum and there will not be one.** An Hz axis needs a fundamental; the arrays only say "harmonic *h* sits at ratio × f0", so with no note sounding there is no horizontal position to draw a partial at. Every candidate fix invented a reference-pitch concept existing for one view alone. **That absence is a held constraint**, restated here so a later session has to delete a sentence saying not to before reintroducing one.

**One frequency→x mapping, used by the trace and the gridlines alike.** Two copies would drift and the loser would lose silently — and **a grid that disagreed with the curve it labels is worse than no grid**, because it reads as authoritative. This is the same "one place decides an appearance" argument the block already applied to its padding.

**It answers `false` to both capability queries**, so the host offers it neither `Scale` nor `Time`. It has no scale modes — its vertical axis is dB against a fixed floor, which is what a spectrum shows — and no time base, since its window is the transform's own length. **The host needed no edit to learn any of that**, which is the return on the capability-query decision made one plan earlier.

**Silence needs no special case.** The spectrum decays smoothly to the floor when the note stops; nothing freezes and nothing prints "no signal". Freezing the last measured frame was rejected for the reason it is always rejected — it shows history when you asked what is happening now.

**A failed tap read keeps the previous frame**, exactly as the measured waveform does — and it matters more here. A torn buffer folded into the smoothed state does not merely flicker for one frame; it **decays out slowly**, so a single bad read would be visible for a second.

**The analyser is prepared lazily and re-prepared on a rate change.** The tap reports no sample rate until the host has prepared it, and this view can be built, laid out and painted before that happens. The rate is compared per tick rather than assumed, because a host may change it under a running editor and every bin frequency depends on it.

**The timer follows visibility**, which is worth more here than in the waveform view: this one runs a 4096-point transform per tick, and a block showing a different view runs none at all.

**Gridlines at 20/30/50/100/200/300/500/1k/…/20k — the conventional 1/2/5 marks — with only the decades labelled.** The block shares a row with three others, so labelling all thirteen would be more text than curve; the intermediate marks are conventional enough to read from the decades either side. The dB gridlines are unlabelled, at a configured interval.

**The trace is walked bin by bin, not per pixel column.** On a log axis the high bins crowd into few columns, which draws as the dense band a real analyser shows there rather than as an artefact. A per-column maximum is the first thing to add if that ever reads as noise rather than as signal.

**Overflow is clamped, unlike the waveform view's absolute mode.** A value above full scale is drawn pinned to the top rather than off the box, because here the overflow carries no information a clipped curve does not — where in the waveform view "louder than the reference" is precisely the information the mode exists to give.

**Channels are averaged to mono**, which its mono producer makes a distinction without a difference today. It matters as a contract: the first stereo tap will show a null where out-of-phase content cancels, and that null is not audible as one.

## Testing

**Two screenshot baselines, and only one of them tests the axis.**

- `WaveformDisplayComponent_Spectrum` — a **posed silent** tap. The curve sits flat along the floor, and everything worth pinning is the frame around it: the log axis, its gridlines, the decade labels, the dB lines and the "Spectrum" label. None of those depends on the signal, which is what makes silence the right fixture for them.
- `WaveformDisplayComponent_SpectrumSine` — the **posed 200 Hz sine**, and this is the frame that makes the mapping checkable. **The peak must sit exactly on the 200 Hz gridline, one line right of the "100" label.** A log axis inverted, offset, or built on the wrong base still draws a believable curve with the peak somewhere else, and nothing but a picture reports that. It is run to steady state rather than captured on one frame, or it would pin the smoothing's transient instead of the axis.

Its arithmetic is tested one level down, in `SpectrumAnalyserTests`. Its config round-trips through `ConfigFactory` in `ConfigFactoryTests`, flipping the refresh rate.

**Not covered:** a real audio thread, the timer actually firing, and how the curve looks under a real 512-partial patch — that last one needs the running plugin.

## History & evolution

**Both measured views shipped permanently blank, and were fixed 2026-09-05.** Neither ever started its timer, so both drew their untouched initial frame forever — reported by the developer as "the spectrum and measured waveform don't show anything when playing a note", with DAW playback on and off alike, because no audio state was ever involved.

**The cause is an ordering inside `juce::Component`, not a mistake in either view's logic.** `addAndMakeVisible()` calls `child.setVisible(true)` **before** `addChildComponent()`. So `visibilityChanged()` always fired while the view still had no parent, and `isShowing()` — which walks to the top-level and requires a peer — took the `parentComponent == nullptr` branch, found no peer of its own, and answered false. Every caller in this plugin adds these views that way, including `WaveformDisplayComponent::switchToView()`, so switching to a measured view through the options menu did not help either.

The fix is to re-evaluate on `parentHierarchyChanged()` as well, which is what `addChildComponent()` fires *after* the parent is set. Both callbacks now route into one `updateTimerState()`, so there is a single place the decision is made rather than two that could drift.

**The screenshot baselines passed the entire time, and that is the transferable half.** `refreshNow()` exists for the headless harness and says so in its own doc; every measured-view baseline poses the tap and calls it directly. So the suite proved these views could *draw* a frame and never once proved they would ever *ask* for one. A test of a component's picture is not a test of what drives it.

`isCapturing()` was added to both views so the gap could be closed by a test rather than by a comment. It is a real question about a live view — "is this thing sampling?" — rather than a peephole into the timer, and being unarmed is exactly what regressed.


**Created 2026-08-29**, the last of the three views and the last component of the measured-views plan set. It completes the display the design record has described since 2026-08-25 as carrying computed waveform, measured waveform and measured spectrum.

**It is the first view added after the host stopped needing to know about views.** The whole of what the host gained for it was a child key, a `ViewType` entry and a menu leaf — no menu logic, no forwarding, no fallback.

## Open questions / friction with Plugin-vision

- **Peak hold is not built**, and neither are menu-selectable smoothing options. Both are named as deliberate holdbacks rather than oversights, and both are cheap once the developer has played with the defaults.
- **Nothing has been looked at under real audio.** Every frame it has drawn was posed. The smoothing constants, the −100 dB floor and the grid's density are all first drafts.
- **There is no dB axis labelling**, so a reader knows the interval only from the header. On a block this narrow that was the trade; it is the first thing to revisit if the view proves hard to read.
- **The unreachable sliver above Nyquist is empty at 44.1 kHz**, which is correct and still looks like missing data. Whether it should be shaded rather than blank is an interface-pass question.

## Reference

**Construction**
- `SpectrumMeasuredViewComponent(ConfigKeys::SpectrumMeasuredViewType key, const AudioTap&)` — resolves the config and sizes one transform's worth of history. Does not start the timer or prepare the analyser; visibility and the first capture do those. The tap must outlive the component.
- `~SpectrumMeasuredViewComponent()` — stops the timer.

**Capabilities** (see the base class)
- `supportsScaleModes()` → **false**. `supportsTimeBase()` → **false**. `getDisplayName()` → `"Spectrum"`.

**Refresh**
- `void refreshNow() override` — one capture outside the timer, for the headless harness.
- `void visibilityChanged() override` — starts the timer while showing, stops it otherwise.
- `void paint(juce::Graphics&) override` — grid, then the smoothed curve, clipped to the view's bounds.

**Private**
- `void captureFrame()` — prepares or re-prepares the analyser on a rate change, reads the tap, and folds the block in. Returns early and keeps the previous frame on an unprepared tap or a failed read.
- `float frequencyToX(double, juce::Rectangle<float>) const` — the one log mapping, used by trace and grid alike.
- `float decibelsToY(float, juce::Rectangle<float>) const` — 0 dB at the top, the config's floor at the bottom, clamped.
- `void paintGrid(juce::Graphics&, juce::Rectangle<float>) const` — the frequency and decibel lines, and the decade labels.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.h`](src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.h)
- [`src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.cpp`](src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/Views/WaveformViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformViewComponent.h)
- [`src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h`](src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h)
- [`src/Core/Analysis/SpectrumAnalyser.h`](src/Core/Analysis/SpectrumAnalyser.h)
- [`src/Core/Analysis/AudioTap.h`](src/Core/Analysis/AudioTap.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.cpp`](src/Generate/Overtone/Units/WaveformDisplayComponent.cpp)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)
