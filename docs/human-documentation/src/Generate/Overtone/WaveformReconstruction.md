# WaveformReconstruction.h / .cpp

## Related docs
- The folder this belongs to: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- The file whose one-implementation rule this copies: [`docs/human-documentation/src/Modulation/EnvelopeCurve.md`](docs/human-documentation/src/Modulation/EnvelopeCurve.md).
- The other reader of the same two arrays, and the source of the partial definition both agree on: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- Where the arrays and their defaults live: [`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md).
- [`docs/conventions.md`](docs/conventions.md) — "Code comments" (the three-surface split this file's contracts follow).

## Role
A class of static functions -- a named scope with a deleted constructor, never instantiated -- that turns the harmonic volume and phase arrays into one cycle of the waveform they describe, by inverse FFT. No graphics, no state, no registry, no component.

## Design reasoning

**It is a separate file so that the drawn trace and the heard sound cannot be produced by two different pieces of arithmetic.** This is the [`EnvelopeCurve`](docs/human-documentation/src/Modulation/EnvelopeCurve.md) rule applied a second time, and for the same failure mode: a display that lies about what you are hearing is the worst thing a synth's visual feedback can do, and no test on either side alone would catch it. The component that paints the trace samples nothing but `reconstruct()`.

The agreement is at the level of a *definition*, not shared code — the engine synthesizes each partial per sample from a two-pole recurrence and this produces a whole cycle at once by transform, which are not remotely the same computation. What they share is the statement that harmonic `h` contributes `volume * sin(2*pi * (h * n/N + phase))`, with phase a fraction of a cycle rather than radians. That is the thing this file's tests pin.

**Inverse FFT, not a sine summed per pixel.** A time-domain waveform drawn from 512 partials *is* an inverse Fourier transform, so computing it as one is the honest form. The alternative — evaluating the sum at every pixel column — is roughly 150,000 `std::sin` calls per refresh against one 2048-point transform.

There is a **useful irony** in this, and it is worth stating because it looks at first like a contradiction. The Fourier approach was tried for the **engine** in 2026-01 and abandoned, because synthesizing continuous audio that way means windowing and overlap-adding across `processBlock()` boundaries, and a moving parameter makes the seams audible. None of that applies to a **display**: there are no block boundaries to carry a window across, nothing is continuous, and one cycle is the whole deliverable. The technique that was wrong for the audio path is the right one here.

**Accepted cost, stated plainly: the harmonic ratio array is not honoured.** An FFT bin is an integer position, so a partial sitting at a non-integer multiple of the fundamental has nowhere to go. Nothing in the plugin can currently write a non-integer ratio, so the reconstruction is exact as of today and the loss is theoretical — but the remap insert is precisely the feature that will produce non-integer ratios, and whatever builds it has to choose between a direct-summation path for the display, a much longer transform, or a stated limitation. **The choice was made knowingly**, with the alternative and its one advantage on the table.

**The axis is phase, not time, and that is why there is no computed spectrum.** One `Cycle` is one period of the waveform however fast it is played, so the file has no sample rate, no fundamental frequency, no aliasing question and no Nyquist limit. The same absence is what rules out a *computed spectrum* view: an Hz axis needs a fundamental, and with no note sounding there is no horizontal position to draw a partial at. Every candidate fix for that would have meant inventing a reference pitch, which is why that view was dropped rather than designed. This file must not acquire one.

**Order 11 (2048 points), not order 10, and the extra octave is load-bearing.** A real-only inverse transform builds the negative half of its spectrum by conjugating the positive half — JUCE's fallback engine does this literally, with a loop from `size/2` upward that writes `input[i] = conj(input[size - i])`. The bin at exactly half the transform size is therefore conjugated *with itself*, and can carry no imaginary part. With 512 harmonics a 1024-point transform would land the topmost partial on precisely that bin, so **harmonic 512 would silently lose its phase** — no crash, no warning, just a wrong picture in one corner of the spectrum. At 2048 every bin from 1 to 512 sits well below the self-conjugate bin at 1024. A `static_assert` holds the relationship, because the failure mode is a wrong image rather than anything that would break a build.

**The bin value is not the harmonic's amplitude, and the two correction factors are the transform's conventions rather than anything about the waveform.** JUCE normalizes its inverse by `1/N` and mirrors the spectrum as above, so one written bin comes back out as `(2/N) * Re(X * e^(i*2*pi*h*n/N))` — a *cosine* of magnitude `2|X|/N`. Two corrections follow: `|X|` is the amplitude times `N/2`, and the angle is turned back a quarter cycle, because a partial here is defined as a sine. Concretely, bin `e + 1` gets `re = (V*N/2) * sin(2*pi*p)` and `im = -(V*N/2) * cos(2*pi*p)`.

**None of that was asserted from memory.** JUCE's sign and scaling conventions were read out of the pinned submodule's own fallback implementation and then pinned by test against an independent direct summation — which is the reason the display cannot quietly draw a phase-inverted or half-amplitude cycle. Getting this wrong is not a visible bug; a sign flip on every partial produces a waveform that still looks plausible.

**`activeCount` is a parameter rather than an assumption.** It is read instead of hard-coding 512, so the function is already correct when the harmonic-count control lands and starts bounding the arrays. It is clamped rather than asserted, so an out-of-range count produces silence or a full spectrum instead of a read past the end of the array.

**The transform object is constructed per call, deliberately and provisionally.** That costs one twiddle-table allocation per reconstruction. It buys statelessness — the function is reentrant, safe to call from anywhere, and has no lifetime to manage — and reconstructions happen on parameter edits, not per frame. A caller that finds the allocation matters should own the transform and hand it in; nothing has measured that it does.

**No normalization happens here.** 512 partials at the default saw's levels peak around 2.5, and what to do about that is a *display* decision with two defensible answers (divide by the cycle's own peak, or by a fixed reference). Both belong to whatever draws the trace, so this returns raw amplitude and stays a statement about the waveform rather than about a box on screen.

## Testing

The tests keep an independent direct summation — one `std::sin` per harmonic per sample, in double — and assert the transform agrees with it. **The reference deliberately shares no code with the production path**, because the whole value of the comparison is that two independent pieces of arithmetic agree. It is written the slow, obvious way and is never to be optimized.

Tolerances are chosen loose enough for float accumulation over 512 partials (`2e-3` for the full default saw, whose own peak is about 2.5) and tight enough that the three failures worth catching cannot pass: an inverted sign, a factor of two in the scaling, and an off-by-one in the bin mapping. All three move a sample by an amount of the same order as the signal.

Two cases are there for specific traps rather than for coverage:

- **A partial at harmonic 7, not harmonic 1.** An off-by-one in the bin mapping is invisible at harmonic 1, where the neighbouring bin is DC and produces near-silence rather than a wrong frequency.
- **The topmost partial at two different phases.** This is the case order 10 would have broken; it fails outright on a transform that drops harmonic 512's phase.

**One thing the second of those taught, found by the test failing:** harmonic 512 gets exactly *four* samples per cycle at this transform size, so its sine hits `0, 1, 0, -1` and its cosine hits `1, 0, -1, 0`. The two phases are as different as that partial can be, and that difference is precisely 1.0 — so the obvious assertion, "the cycles differ by more than an amplitude", is false for the very case it was written to check. The threshold is half an amplitude instead. The general point is that the topmost partial is barely sampled by definition, and intuitions about waveform shape do not survive up there.

## History & evolution

**Converted from a namespace to a class, 2026-09-05.** Part of the seven-scope normalization that opened the musical-scale work; see [`docs/conventions.md`](docs/conventions.md) -> "A scope holding shared functions or shared constants is a class with a deleted constructor". No call site, no behaviour and no rendered pixel changed -- `X::y` reads identically either way -- so the whole conversion touched only the declaring file. The point of the rule is that the deleted constructor states the intent a namespace leaves unsaid: this type is a named scope, never an object.

**Created 2026-08-28**, as the first chapter of the computed waveform display — the headless numerical half, written and tested before any component existed, specifically so the transform's conventions were pinned by a test rather than trusted while a picture was also being debugged.

It is the fourth piece of the OvertoneGenerator design set. The three before it moved the harmonic volume, phase and ratio arrays out of the automatable parameter tier and into domain state, which is what made a display possible to write against a stable, cheap-to-read source in the first place.

The **computed view is the only one of the display's three views that was buildable at all** on this date. The other two — a measured waveform and a measured spectrum — both need a lock-free audio-to-UI snapshot path that does not exist and has not been designed. The computed view needs nothing from the audio thread: it is a pure function of two arrays, correct before a note has ever been played, and consequently the only one of the three that can carry a screenshot baseline.

## Open questions / friction with Plugin-vision

- **The ratio array is the known gap**, and the remap insert is the feature that closes or formalizes it. See the design reasoning above; the decision is recorded rather than left to be rediscovered.
- **Whether the transform should be hoisted out of the function** is unmeasured. The allocation is real but nothing has shown it matters at edit-time refresh rates.
- **`activeCount` has no real source yet.** `DomainStateRegistry::getActiveCount()` exists and is what a caller passes, but nothing currently narrows the harmonic arrays, so every call today passes 512. The parameter is there so the function does not have to change when that stops being true.

## Reference

All members are `static` members of `class WaveformReconstruction`, whose constructor is deleted. The `.cpp` defines them qualified (`void WaveformReconstruction::reconstruct(...)`) rather than reopening a scope, since a class cannot be reopened.

- `constexpr int fftOrder = 11` / `constexpr int cycleSamples = 1 << fftOrder` — the transform size and the cycle length, which are the same number. Order 11 rather than 10 for the self-conjugate-bin reason above.
- `using Cycle = std::array<float, cycleSamples>` — one complete cycle on a phase axis.
- `using HarmonicArray = std::array<float, Constants::harmonicAmount>` — a per-harmonic value, element `e` being the `(e+1)`th partial.
- `void reconstruct(const HarmonicArray& volumes, const HarmonicArray& phases, int activeCount, Cycle& out)` — the whole file. Allocation-free of its own, reentrant, fully overwrites `out`. Not cheap enough for a `paint()`.
- `float peakOf(const Cycle& cycle)` — the largest absolute sample, exactly 0 for silence. Separate from `reconstruct()` because the two display scale modes want the peak of different cycles.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/WaveformReconstruction.h`](src/Generate/Overtone/WaveformReconstruction.h)
- [`src/Generate/Overtone/WaveformReconstruction.cpp`](src/Generate/Overtone/WaveformReconstruction.cpp)

**Related — source for files this doc refers to:**
- [`src/Tests/UnitTests/WaveformReconstructionTests.cpp`](src/Tests/UnitTests/WaveformReconstructionTests.cpp)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Modulation/EnvelopeCurve.h`](src/Modulation/EnvelopeCurve.h)
