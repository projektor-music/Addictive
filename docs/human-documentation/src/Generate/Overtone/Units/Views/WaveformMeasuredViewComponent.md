# WaveformMeasuredViewComponent.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md).
- The base it derives, and the capability queries it answers: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md).
- Its own config: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.md).
- The view it is the counterpart to: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md).
- Where its samples come from: [`docs/human-documentation/src/Core/Analysis/AudioTap.md`](docs/human-documentation/src/Core/Analysis/AudioTap.md).
- How it decides where a frame starts: [`docs/human-documentation/src/Core/Analysis/WaveformTrigger.md`](docs/human-documentation/src/Core/Analysis/WaveformTrigger.md).
- The block that hosts it and owns its menu: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md).
- [`docs/glossary.md`](docs/glossary.md) — **tap**, **trigger**, **time base**.

## Role
A triggered oscilloscope over the generator's actual output: what the plugin is hearing, drawn on a time axis.

## Design reasoning

**It is the counterpart to the computed view, and the pair only makes sense as a pair.** The computed view draws what the harmonic arrays describe; this draws what comes out after the envelope, the output module and every modulator have had their say. **A patch whose computed trace is at full height and whose measured trace is flat is muted, or its envelope has closed** — and seeing those two pictures disagree is the whole reason the block carries both. That is also the design record's own justification for W5: watching a bass or kick cycle evolve under the envelope is something a static one-cycle view cannot show, and it is close to the developer's psytrance and percussion use case.

**The axis is time, not phase**, which is the other half of that contrast. A window is a duration in milliseconds, so the same patch played an octave higher shows twice as many cycles. The computed view's axis is one period regardless of pitch.

**The window is user-chosen rather than detected, and the reason invalidated the recommendation rather than outweighing it.** The developer's words: *"the signal coming out of this portion of the oscillator is not guaranteed to be harmonic, doing cycle detection might break whereas a user selectable timing window is always going to work."* The ratio array exists precisely to allow an inharmonic series, and the planned remap insert is what will start writing arbitrary ratios into it — so a stretched patch has no period to find.

*Rejected:* **a fixed authored window** — real-scope behaviour, and comparable against other scopes in the chain by the spectrum's own argument, but it is one bass cycle at 50 Hz and a solid block of colour at 1 kHz. *Rejected:* **an adaptive window of N detected periods** — it would have made the computed and measured waveforms directly comparable, which is the block's whole reason for carrying both, and the trigger's crossing search already yields the period for free. It lost to the inharmonic argument, and the shape of that loss matters: **it would have worked today and silently degraded exactly when the remap insert landed.**

**Two vertical scale modes, and Absolute does NOT mean what it means in the computed view.** Normalised divides by the frame's own peak, as it does there. Absolute divides by **full scale** — a fixed ±1 — because this signal has already passed through the output module and the envelope, so the default sawtooth's peak would be a yardstick from a different measurement entirely. Full scale is what a real scope shows and is where clipping becomes visible. **Same enum, two references, neither wrong for the other's job**, and both views' headers say so because two scale modes sharing a name and meaning different things is exactly the drift these docs exist to prevent.

**It owns a `juce::Timer` rather than subscribing to a shared editor tick**, and the reason is lifetime rather than efficiency: the timer's life then tracks the view's own. A block showing the computed view runs nothing, with no subscription to manage and no "is anyone looking at this" bookkeeping. It follows visibility, so a hidden view costs nothing.

**A failed read keeps the previous frame and repaints nothing.** This is the one place the tap's tearing protocol becomes visible: `readLatestMono()` returning false means the writer lapped the reader mid-copy, which is ordinary. Redrawing stale data as though the read had succeeded would turn a non-event into a visible stutter.

**The trigger's fallback is deliberately indistinguishable from a real trigger here too.** Silence produces no crossing, so the trace is untriggered — and that is the right picture of silence. Nothing in this view branches on whether the trigger fired.

**Buffers are sized once from the analysis ceiling, not from the tap's current capacity.** The tap reports zero until the host has prepared it, and this view can be built, laid out and painted before that happens. Sizing from `Constants::analysisTapCapacitySamples` is also what keeps a tick allocation-free.

**`setWindowMilliseconds()` clamps rather than trusting its caller.** The tap's ring was sized for `Constants::analysisMaxWindowMilliseconds`; a longer window would eat the headroom the trigger searches back through instead of failing. **Silent shortening is exactly the degradation that reads as a design choice**, so it is prevented at the boundary even though the block's option list already respects the ceiling.

**The trace is a polyphonic sum and is unreadable above one or two voices.** That is an accepted cost recorded in the design record, not a defect: the tap sits after voice summation, which is what makes it comparable against a scope later in the chain. Nothing mitigates it and nothing was meant to.

**Channels are averaged to mono**, which its mono producer makes a distinction without a difference today. It matters as a contract: the first stereo tap will show a null where out-of-phase content cancels, and that null is not audible as one.

**`refreshNow()` exists for the headless harness**, which never runs a timer. It is the only route to a deterministic frame, and it does exactly what a tick does — including keeping the previous frame on a failed read. It **became an override on the base** when the spectrum view arrived and needed the same hook, replacing a `getMeasuredView()` accessor on the host that would otherwise have grown one per view.

## Testing

**Two screenshot baselines, and only one of them tests anything.**

- `WaveformDisplayComponent_Measured` — a **posed silent** tap. It pins the chrome, the label reading "Measured" rather than "Computed", and that the view draws at all rather than leaving the panel empty. **Silence is posed into the tap rather than the tap left unprepared**, and that distinction is load-bearing: an unprepared tap makes `captureFrame()` return early, so the picture would be identical whether or not the read path worked. Posing silence runs read → trigger → copy → draw and leaves only the data trivial.
- `WaveformDisplayComponent_MeasuredSine` — a **posed 200 Hz sine**, which at the default 20 ms window is exactly four cycles. This is the frame that tests something: a broken trigger, a wrong window length and a doubled scaling all still draw a flat line on silence, and all three are visible here at once. **A partial cycle at either edge means the trigger moved.**

**Both exist because the design record's claim that the measured views cannot be baselined turned out to be false.** Its own wording left the escape hatch — "cannot be baselined *without a fixed synthetic state*" — and a posed tap is exactly that state. The correction is recorded against W5.

Its arithmetic is tested one level down, in `WaveformTriggerTests`. Its config round-trips through `ConfigFactory` in `ConfigFactoryTests`, flipping the refresh rate.

**Not covered:** anything involving a real audio thread, the timer actually firing, or how the trace looks under a real patch with 512 partials — that last one needs the running plugin.

## History & evolution

**The window options were reopened, and the trace learned to be drawn (2026-09-05).** The developer used the block and asked for 20/50/100/500/1000 ms in place of 5/10/20/50, because low notes were the hard case: at a 50 ms ceiling a 40 Hz fundamental gets two cycles, which is the length at which a trace is least readable.

**The original ceiling's reasoning had the argument backwards for that case.** `Constants` justified 50 ms as "a full cycle of the lowest note anyone can hear", with anything longer dismissed as showing a block of colour rather than a waveform. What a long window shows is not the wave but its **envelope**, and on a bass note that is the picture worth having. The old comment is kept in the constant's history rather than deleted, because the worry behind it was real.

**It was real, and it is answered in the drawing rather than by refusing the option.** Once a window holds more samples than the view is wide, a polyline through every sample draws whichever sample each column happened to land on — a moire of the sampling rather than the signal. A 1 s window is 44,100 samples over a few hundred columns. `computeColumnExtents()` reduces the frame to one lowest/highest pair per pixel column instead, which is what a scope and every DAW draw: the trace becomes the true envelope, no sample is skipped, and the drawn point count stops depending on the window at all. Raising the ceiling **without** that reduction would have produced exactly the block the old comment predicted, and would have stroked 44,100 segments thirty times a second to do it.

Below the view's own width nothing is reduced and the samples are drawn as they are, so the short windows look as they always did — the `WaveformDisplayComponent_MeasuredSine` baseline moved by 3.89% of its pixels, all of it anti-aliasing on the same curve.

**The cost is memory, and it is paid per tap.** The ring is sized for the ceiling at the highest supported rate, so it went from about 77 kB to about 806 kB for one mono tap. Eight oscillator lanes would pay that eight times.


**A read that asked for the whole ring could never be certified, fixed 2026-09-05.** The capture clamped its history to the tap's capacity, and its own comment claimed that a host running faster than the ring was sized for would see "the window shorten rather than the read failing". The opposite happened: clamping *to* the capacity is what produces the broken case. `AudioTap` certifies a read by asking whether the writer advanced further than the ring's spare room, so a read covering every sample has no spare room and one pushed sample refuses it. At 192 kHz the 50 ms option asked for exactly `(50 + 50) x 192 = 19,200` samples against a 19,200-sample ring — zero slack, every read refused, the trace frozen for good.

The size decision moved into `planRead()`, a public static that reserves `Constants::analysisReadSlackMilliseconds` before measuring anything else. It is public and pure so the *composition* of this rule with the tap's validity rule can be asserted directly, which is the only way this class of failure is visible — each half was correct on its own, and `AudioTapTests`, `WaveformTriggerTests` and every screenshot baseline were green throughout.


**Both measured views shipped permanently blank, and were fixed 2026-09-05.** Neither ever started its timer, so both drew their untouched initial frame forever — reported by the developer as "the spectrum and measured waveform don't show anything when playing a note", with DAW playback on and off alike, because no audio state was ever involved.

**The cause is an ordering inside `juce::Component`, not a mistake in either view's logic.** `addAndMakeVisible()` calls `child.setVisible(true)` **before** `addChildComponent()`. So `visibilityChanged()` always fired while the view still had no parent, and `isShowing()` — which walks to the top-level and requires a peer — took the `parentComponent == nullptr` branch, found no peer of its own, and answered false. Every caller in this plugin adds these views that way, including `WaveformDisplayComponent::switchToView()`, so switching to a measured view through the options menu did not help either.

The fix is to re-evaluate on `parentHierarchyChanged()` as well, which is what `addChildComponent()` fires *after* the parent is set. Both callbacks now route into one `updateTimerState()`, so there is a single place the decision is made rather than two that could drift.

**The screenshot baselines passed the entire time, and that is the transferable half.** `refreshNow()` exists for the headless harness and says so in its own doc; every measured-view baseline poses the tap and calls it directly. So the suite proved these views could *draw* a frame and never once proved they would ever *ask* for one. A test of a component's picture is not a test of what drives it.

`isCapturing()` was added to both views so the gap could be closed by a test rather than by a comment. It is a real question about a live view — "is this thing sampling?" — rather than a peephole into the timer, and being unarmed is exactly what regressed.


**Created 2026-08-29** as Chapter 2 of the measured-waveform plan, built and wired but **not reachable**: nothing selected it until Chapter 3 added the `View` menu. That ordering was deliberate — it kept the four computed-view baselines pixel-identical through the chapter that added the class, so the label diff in the next chapter was unambiguous.

**It is the first component in the plugin that depends on the audio thread**, however indirectly. Every other view and control reads parameters or domain state; this reads samples that an audio callback wrote.

## Open questions / friction with Plugin-vision

- **Nothing has looked at it under a real patch.** Every frame it has ever drawn was posed. The trigger's stability on 512 partials, the refresh rate feeling right, and the label's contrast where the trace passes behind it are all things only the running plugin can answer.
- **The polyphonic sum is unreadable above one or two voices**, accepted and unmitigated. Sync-to-note triggering is the designed-and-declined fix if that proves worse than expected.
- **The window does not persist**, matching the scale mode's own session-local decision. Nothing said it should.
- **There is no time axis drawn** — no gridlines, no millisecond markings, no zero line. The trace is the whole picture. Whether that is enough is a question for the interface pass.

## Reference

**Construction**
- `WaveformMeasuredViewComponent(ConfigKeys::WaveformMeasuredViewType key, const AudioTap&)` — resolves the config and sizes both buffers to the analysis ceiling. Does not start the timer; visibility does. The tap must outlive the component.
- `~WaveformMeasuredViewComponent()` — stops the timer. Required: a running timer calls back into freed memory.

**Capabilities** (see the base class)
- `supportsScaleModes()` → true. `supportsTimeBase()` → true. `getDisplayName()` → `"Measured"`.

**Scale and time**
- `getScaleMode()` / `setScaleMode(ScaleMode)` — Absolute is **full scale** here, not the computed view's reference.
- `getWindowMilliseconds()` / `setWindowMilliseconds(double)` — clamped to the analysis ceiling.

**Refresh**
- `void refreshNow()` — one capture outside the timer, for the headless harness.
- `void visibilityChanged() override` — starts the timer while showing, stops it otherwise.
- `void paint(juce::Graphics&) override` — strokes the captured frame across `getLocalBounds()`; a flat centre line before the first capture.

**Private**
- `void captureFrame()` — read → trigger → copy → peak → repaint, returning early and keeping the previous frame on an unprepared tap or a failed read.
- `std::vector<float> history` / `frame` — sized once, never resized.
- `int frameLength` / `float framePeak` — how much of `frame` is live, and its peak.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.cpp`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/Views/WaveformViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h)
- [`src/Core/Analysis/AudioTap.h`](src/Core/Analysis/AudioTap.h)
- [`src/Core/Analysis/WaveformTrigger.h`](src/Core/Analysis/WaveformTrigger.h)
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.cpp`](src/Generate/Overtone/Units/WaveformDisplayComponent.cpp)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)
