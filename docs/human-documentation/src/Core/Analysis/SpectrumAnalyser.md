# SpectrumAnalyser.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/Analysis/_module.md`](docs/human-documentation/src/Core/Analysis/_module.md).
- Where its samples come from: [`docs/human-documentation/src/Core/Analysis/AudioTap.md`](docs/human-documentation/src/Core/Analysis/AudioTap.md).
- Its only caller: [`docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md).
- The sibling free function extracted for the same reason: [`docs/human-documentation/src/Core/Analysis/WaveformTrigger.md`](docs/human-documentation/src/Core/Analysis/WaveformTrigger.md).
- The other FFT in the plugin, running the opposite direction: [`docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md).
- [`docs/glossary.md`](docs/glossary.md) — **analyser**, **scope**, **tap**.

## Role
Turns a block of recent audio into a smoothed magnitude spectrum in dB, one value per FFT bin.

## Design reasoning

**Headless and extracted before its consumer, for the third time in this set.** A measured view is hard to judge by eye, so its correctness has to come from unit tests; a class that takes a buffer and hands back numbers is testable where the same arithmetic inside a timer-driven component is not. The forward FFT is the same `juce::dsp::FFT` the reconstruction already uses in the other direction, so the type is not new here — only the direction.

**The asymmetric smoothing is the design, not a polish step.** A raw FFT frame redrawn at 30 Hz jitters several dB per frame even on a perfectly steady tone, because each frame is a different window over a signal that is not periodic in it. Fast attack keeps a kick's spectrum legible as it happens; slow decay is what stops the flicker. A percussion-heavy use case is exactly where that matters — the measured waveform's own justification was watching a kick.

*Rejected:* **no smoothing**, which is maximally honest and maximally twitchy. *Rejected:* **symmetric per-bin exponential smoothing** — one constant instead of two, and the standard answer — because it must choose between smearing transients and staying twitchy, and there is no setting that is both. **Deliberately held back:** a separate **peak-hold trace**, which is the single most useful addition to an analyser and is still not shipped first, because it is a second trace, a second colour role, a reset rule and a hold time, none of which is needed to answer whether the tap works.

**Both time constants arrive in milliseconds and are converted here.** They are not per-frame fractions because a fraction that looks right at 30 Hz is twice as fast at 60 — a refresh-rate change would silently alter the feel, which is the kind of drift nobody goes looking for. The conversion is a one-pole coefficient from the time constant and the frame interval, so a caller changing either keeps the same perceived behaviour. **A time constant of zero means instant**, which is the honest reading of "no smoothing" rather than a special case bolted on.

**They live on the calling view's config rather than here.** Their values are a judgement about content; the arithmetic is a fact. Keeping them out of `Core/` is also what makes promoting them to menu-selectable options later a *config change rather than a refactor*, which is the developer's stated intent: *"maybe multiple smoothing options in the menu, we will decide that later once I have a design to play with."*

**The dB reference is computed from the window's own sum, not authored.** Half the sum, because a real sine's energy splits between its positive and negative frequency — so a full-scale sine reads exactly 0 dB. Measuring it rather than assuming Hann's mean is 0.5 means **changing the window cannot silently move the whole scale by a few dB**. JUCE's own window normalisation is switched off for the same reason: it would scale twice, and the result would be a spectrum that is wrong by a constant nothing would think to look for.

**`binCount` is `fftSize / 2 + 1`, not `fftSize / 2`.** The extra one is Nyquist's own bin, and keeping it is what makes `getBinFrequency()` map the last bin to exactly half the sample rate rather than one spacing short. Dropping it draws a spectrum that looks right and is not.

**The size relationships are `static_assert`-ed rather than assumed**, which is the general shape of the lesson the inverse transform left behind: [`WaveformReconstruction`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md) found that a real-only *inverse* silently drops the phase of the bin at half the transform size. This is the forward direction and does not hit that case, but trusting a size relationship instead of stating it is the same mistake one step earlier.

**dB is clamped before the log, not after.** `log10(0)` is negative infinity, and one infinity folded into a smoothed bin would never decay back out of it — that bin would be dead for the rest of the session, drawing nothing while everything around it worked.

**`prepare()` resets the smoothed state rather than keeping it.** A rate or smoothing change makes the held values describe a different measurement, and decaying out of them would show a spectrum that was never measured.

**4096 points, Hann.** At 48 kHz that is ~11.7 Hz bins and ~85 ms of history. 8192 would roughly halve the low-end bin spacing but smears 170 ms into one frame, which fights the fast-attack behaviour the smoothing exists for.

**Deliberately not handled:** overlap between successive frames (each call analyses the block it is given, and a polled reader has no continuity to preserve), any window but Hann, phase (a magnitude spectrum discards it and nothing wants it back), and **a computed spectrum** — see below.

**There is no computed spectrum and there will not be one.** An Hz axis needs a fundamental; the harmonic arrays only say "harmonic *h* sits at ratio × f0", so with no note sounding there is no horizontal position to draw a partial at. Every candidate fix invented a reference-pitch concept existing for one view alone. **That absence is a held constraint, not a gap**, and it is stated in this file as well as in the reconstruction's so that a later session has to delete two sentences saying not to before reintroducing one.

## Testing

`SpectrumAnalyserTests` — eight cases. Every failure guarded here produces a *plausible* spectrum: a bin mapping off by one still draws a believable curve with every partial somewhere else, a dB reference off by 6 draws the same shape a little lower, and an unclamped floor draws nothing at all once a bin reaches silence.

**The asymmetry case is why the suite exists**, and it needed correcting before it was right. The first version timed a fall from 0 dB to −100 dB's neighbourhood against a rise from the floor, and **it failed on correct behaviour**: the dB scale compresses, −40 dB is only 40 of the 100 dB a decay covers, and the last stretch to the floor is where nearly all of a slow decay's time goes. Comparing a short fall against a long rise measures the scale, not the smoothing. Both directions are now timed across the **same 50 dB**, with the bin saturated first so the fall starts from a settled reading: **1 frame up, 9 down** at 20 ms / 400 ms against a 33.3 ms frame.

**The control case runs the same signal with both constants set slow**, which is what stops every other assertion passing for a bug that used one coefficient in both directions.

**The "off-centre sine spreads as Hann predicts" case the plan asked for was dropped deliberately.** Asserting a window's exact leakage shape asserts JUCE's implementation rather than this class's use of it, and would fail on a future window change that was correct. What replaced it is stronger and is about *this* code: a full-scale sine reads **0 dB**, and a half-scale sine reads **6.02 dB lower**. The first pins the reference absolutely, the second relatively — so a deliberate redefinition of 0 dB still leaves one assertion standing.

**Not covered:** how the view maps bins to pixels, which is the view's own log axis.

## History & evolution

**Created 2026-08-29**, as the last plan of the measured-views set and the only one whose ingredients all already existed — the tap, the view socket, and a proven timer/read path.

## Open questions / friction with Plugin-vision

- **Peak hold is not built.** It is the obvious next addition and is deliberately absent; the design record names it as held back rather than unconsidered.
- **Menu-selectable smoothing is not built**, but the constants are on the config specifically so it is a config change when wanted.
- **Every number here was chosen by reasoning, not by listening.** 20 ms / 400 ms, the 4096-point size and the −100 dB floor are all first drafts pending the running plugin.
- **There is no overlap between frames**, so at 30 Hz roughly two-thirds of the audio between frames is never analysed. That is invisible on steady material and may matter on fast transients; adding overlap is a change to this class alone.

## Reference

**Constants**
- `fftOrder = 12`, `fftSize = 4096`, `binCount = fftSize / 2 + 1` — DC through Nyquist inclusive.

**Setup**
- `void prepare(double sampleRate, double frameIntervalMilliseconds, double attackMilliseconds, double decayMilliseconds, float floorDb)` — builds the window and transform, converts both time constants, and resets the smoothed state to the floor. Allocates.

**Per frame**
- `void process(const float* samples, int numSamples) noexcept` — windows, transforms, converts to dB, folds into the smoothed state. Allocation-free. A short block is zero-padded; an over-long one uses its **last** `fftSize` samples.

**Reading**
- `const std::vector<float>& getMagnitudesDb() const noexcept` — always `binCount` long, floor-valued before the first `process()`. 0 dB is a full-scale sine at a bin centre.
- `double getBinFrequency(int bin) const noexcept` — bin 0 is DC, `binCount - 1` is exactly Nyquist. 0 before `prepare()`.
- `double getSampleRate() const noexcept`.

## Source files

**Documents this file:**
- [`src/Core/Analysis/SpectrumAnalyser.h`](src/Core/Analysis/SpectrumAnalyser.h)
- [`src/Core/Analysis/SpectrumAnalyser.cpp`](src/Core/Analysis/SpectrumAnalyser.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Analysis/AudioTap.h`](src/Core/Analysis/AudioTap.h)
- [`src/Core/Analysis/WaveformTrigger.h`](src/Core/Analysis/WaveformTrigger.h)
- [`src/Generate/Overtone/WaveformReconstruction.h`](src/Generate/Overtone/WaveformReconstruction.h)
- [`src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.cpp`](src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.cpp)
- [`src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h`](src/Generate/Overtone/Units/Views/SpectrumMeasuredViewConfig.h)
- [`src/Tests/UnitTests/SpectrumAnalyserTests.cpp`](src/Tests/UnitTests/SpectrumAnalyserTests.cpp)
