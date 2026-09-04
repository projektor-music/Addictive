# WaveformTrigger.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/Analysis/_module.md`](docs/human-documentation/src/Core/Analysis/_module.md).
- Where the samples it searches come from: [`docs/human-documentation/src/Core/Analysis/AudioTap.md`](docs/human-documentation/src/Core/Analysis/AudioTap.md).
- Its only caller: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md).
- The other headless function extracted for the same reason: [`docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md).
- [`docs/glossary.md`](docs/glossary.md) — **trigger**, **time base**.

## Role
Decides where in a buffer of recent audio a trace should start, so successive frames of the same steady signal are drawn at the same phase instead of sliding.

## Design reasoning

**Headless, and extracted before its consumer existed.** The design record says only the computed waveform view is screenshot-testable, so a measured view's correctness has to come from unit tests or from nowhere. A pure function over a buffer is testable; the same logic inside a timer-driven component is not. This is the shape [`WaveformReconstruction`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md) already set for the computed half, for the identical reason.

**The hysteresis is the whole design, not a refinement of it.** A rising-zero-crossing search is the textbook answer and is useless on this content: an additive patch with 512 partials crosses zero many times per cycle, so a naive search latches onto whichever high harmonic crossed last. Requiring the signal to have fallen below a negative band before a crossing counts is what makes a high harmonic's wiggle fail to re-trigger.

**And the failure it prevents is worse than jitter.** Measured on a 220 Hz sine plus a half-amplitude 15th harmonic, across four buffer offsets: with the band, the trigger lands at fundamental phase 0.94208, 0.94208, 0.94208 and 0.94333. Without it: 0.061, 0.542, 0.542 and 0.539 — **half a cycle out**, so the trace flips between drawing a peak and drawing a trough. That is not a scope that is slightly unstable; it is a scope showing two different pictures of one signal.

**The band is a fraction of the buffer's own peak, never an authored absolute.** A fixed threshold is correct at exactly one level: too high and a quiet patch never arms, too low and it stops rejecting harmonics.

**The fraction is a parameter, not a constant here**, and that is a deliberate placement. How much hysteresis a signal wants is a tuning decision about the view's content; the algorithm is a fact. Putting the number in `Core/` would have made a view's judgement call look like arithmetic. It lives on [`WaveformMeasuredViewConfig`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.md) at 0.5.

**It finds a crossing, never a period**, and that is what makes it survive the thing that killed the alternative. Cycle detection would have let the trace show a fixed number of periods — which would have made the computed and measured waveforms directly comparable, the block's whole reason for carrying both. It was rejected because the harmonic ratio array exists precisely to allow an inharmonic series, and the planned remap insert is what will start writing arbitrary ratios into it. Cycle detection would have worked *today* and silently degraded exactly when that landed — the same class of trap as the ratio array not being honoured in the computed view. Triggering needs only a crossing, which inharmonic content still has; the trace is simply less stable there, which is honest rather than broken.

**The peak is measured across the whole buffer, not across the window that will be drawn.** The window is not known until the search has finished, so taking the peak from it would make the threshold depend on the result it is used to compute.

**The scan runs forwards, remembering the last qualifying crossing.** The plan this was built from describes searching backwards from the newest valid start; both reach the same answer — the newest qualifying crossing — and forwards is far easier to state correctly, because "has fallen below the band since the previous trigger" is a fact about the past. The state machine wants to run in the direction the audio did.

**A buffer with no qualifying crossing returns the newest drawable window rather than failing**, and there is deliberately **no way for a caller to tell that from a real trigger**. Silence and a DC offset both have no crossings, and drawing an untriggered trace of the right audio is correct where refusing to draw is not. A view that drew differently for "untriggered" would be showing the user an internal state they cannot act on.

**`-1` is reserved for a request that cannot be served at all** — a null buffer, a non-positive length, a window longer than the buffer. That is a caller error rather than a signal condition, and keeping it distinct from the fallback is what stops a clamped answer being mistaken for a start a caller may read a full window from. Every other result is guaranteed to leave a full window inside the buffer, which is what lets the caller skip its own bounds check.

**Deliberately not handled:** interpolation to a sub-sample crossing (the trace is drawn on sample boundaries anyway, so it would buy sub-pixel stability nobody can see), falling-edge and level triggering, and any notion of "no trigger found" reaching the caller.

## Testing

`WaveformTriggerTests` — seven cases, and the design of the suite is itself a finding.

**The obvious assertion is wrong.** "The trigger lands on the fundamental's rising zero crossing" is the tempting claim and it fails on correct behaviour: with a strong high harmonic the composite crosses zero *earlier* than the fundamental does, consistently. **Stability across buffer offsets is the contract; landing on a particular phase is not.** This was measured in a throwaway simulation before the C++ was written, which is the only reason the suite does not assert something that would have forced a "fix" to working code.

**The no-band case is the control that stops the suite passing for the wrong reason.** Every stability assertion is also satisfied by a trigger that never moves because it never fires; running the same signal with the band disabled and asserting the result is *worse than a quarter cycle out* is what proves the band is doing the work.

Also pinned: silence, positive DC and negative DC all fall back (negative DC takes a different path — it arms immediately and never rises to trigger); an unservable request is refused with `-1` rather than clamped to 0; a window exactly the buffer's size has one legal answer; and every result across a spread of window lengths leaves a full window in range.

**Its drawn output is pinned separately**, by the `WaveformDisplayComponent_MeasuredSine` screenshot baseline — four whole cycles of a 200 Hz sine, where a partial cycle at either edge means the trigger moved. The two are worth having together because the unit test cannot see the drawing and the baseline cannot report a phase.

## History & evolution

**Converted from a namespace to a class, 2026-09-05.** Part of the seven-scope normalization that opened the musical-scale work; see [`docs/conventions.md`](docs/conventions.md) -> "A scope holding shared functions or shared constants is a class with a deleted constructor". No call site, no behaviour and no rendered pixel changed -- `X::y` reads identically either way -- so the whole conversion touched only the declaring file. The point of the rule is that the deleted constructor states the intent a namespace leaves unsaid: this type is a named scope, never an object.

**Created 2026-08-29**, as the first chapter of the measured-waveform plan, before the view that uses it existed.

**Two deviations from the plan it was built from**, both because the plan's sketch could not be implemented as written: `findStart()` takes the hysteresis fraction as a parameter, since the sketched signature had no way to receive a value the same chapter said was config-authored; and the scan runs forwards rather than backwards.

## Open questions / friction with Plugin-vision

- **The hysteresis fraction has one authored value and no evidence beyond one synthetic signal.** 0.5 was chosen because it rejects a half-amplitude 15th harmonic; nothing has tested it against a real patch with 512 partials, and the developer's own ear on the running plugin is what will settle it.
- **Sync-to-note triggering is designed-and-declined, not undesigned.** If the scope proves unstable in practice on harmonic content, the engine already computes the fundamental and one more atomic would carry it. It lost because the logic would not travel with a general tap — a post-effects scope has no fundamental to ask for — and because the tap sits after voice summation, so it is exact for one voice and quietly wrong for two.
- **Nothing triggers on anything but a rising edge.** A falling-edge or level trigger is what a real scope offers and neither has a consumer here.

## Reference

`findStart()` is the sole `static` member of `class WaveformTrigger`, whose constructor is deleted. The `.cpp` defines it qualified (`int WaveformTrigger::findStart(...)`) rather than reopening a scope, since a class cannot be reopened.

- `int findStart(const float* samples, int numSamples, int windowLength, float hysteresisFraction) noexcept` — the newest qualifying rising crossing that leaves a full window ahead of it; the newest valid start when none qualifies; `-1` when the request cannot be served. `hysteresisFraction` is clamped to 0..1, and 0 reduces this to the naive crossing search.

## Source files

**Documents this file:**
- [`src/Core/Analysis/WaveformTrigger.h`](src/Core/Analysis/WaveformTrigger.h)
- [`src/Core/Analysis/WaveformTrigger.cpp`](src/Core/Analysis/WaveformTrigger.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Analysis/AudioTap.h`](src/Core/Analysis/AudioTap.h)
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.cpp`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.cpp)
- [`src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h`](src/Generate/Overtone/Units/Views/WaveformMeasuredViewConfig.h)
- [`src/Tests/UnitTests/WaveformTriggerTests.cpp`](src/Tests/UnitTests/WaveformTriggerTests.cpp)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)
