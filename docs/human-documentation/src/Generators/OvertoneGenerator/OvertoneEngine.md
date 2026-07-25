# OvertoneEngine

## Related docs
- Module doc: [`docs/human-documentation/src/Generators/OvertoneGenerator/_module.md`](docs/human-documentation/src/Generators/OvertoneGenerator/_module.md).
- Parameters it reads: [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md), [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- `harmonicAmount` and the reference constants: [`docs/human-documentation/src/Core/Util/Constants.md`](docs/human-documentation/src/Core/Util/Constants.md).
- The abandoned intermediate implementation: [`docs/human-documentation/src/Core/Util/Cordic.md`](docs/human-documentation/src/Core/Util/Cordic.md).
- The UI that writes the parameters it reads: [`docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditor.md`](docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditor.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §7 "Voice Model", §5 "Oscillator Types".
- [`docs/lessons.md`](docs/lessons.md) — five 2026-07-16 entries covering the bugs below.

## Role
The additive DSP engine: a fixed pool of voices, each holding up to 512 harmonic oscillators driven by a two-pole recurrence relation, summed to a mono signal.

## Design reasoning

**The recurrence relation is the whole performance story.** Each harmonic is a two-pole resonator: `y[n] = 2·cos(θ)·y[n−1] − y[n−2]`. The cost that matters is what happens *per sample* — one multiply and one subtract, no trigonometry at all. Trig is paid **only at note-on and at retunes**, where each harmonic needs one `cos()` and two `sin()` to establish its coefficient and its two seed samples. That is the difference between this and every approach that preceded it: the alternatives were constant-factor improvements on per-sample trig, and this removes per-sample trig entirely.

**`activeHarmonicCount` gates the inner loop instead of a per-sample Nyquist test.** `computeActiveHarmonicCount()` walks harmonics until one exceeds Nyquist and stops — valid because harmonic frequency is **monotonic in `h`**, which a constant additive offset does not change (the code says so at the `break`). `readSample()` then simply loops to that count. Worth knowing: this monotonicity is exactly what a future per-harmonic frequency array would destroy.

**Voices are a fixed pool, allocated once.** `prepareToPlay()` sizes `activeNotes` to `maxNotes` and nothing resizes it afterwards — no allocation ever happens on the audio thread. `allocateNote()` takes the first free slot, or steals the **oldest-triggered** note (tracked by a monotonically increasing `noteOnSequence`) when full.

**Live retuning is a dirty-check, not a listener.** `tuningParametersChanged()` compares five cached atomics against their last-seen values; only a real change triggers `retuneAllActiveNotes()`. The five parameters are read through **cached atomic pointers** resolved once in the constructor, never by string lookup. `ParameterConfigs::pitchUpdateStrategy` selects whether that check runs every sample (`SampleAccurate`) or every `pitchRetunePeriodSamples` (`Periodic`) — a deliberately buffer-size-independent period.

**`retuneHarmonics()` is the subtle part, and every branch of it is a fixed bug** (see History). Three cases:
- **Silenced** (frequency ≤ 0 with aliasing disabled): zero both state samples. Zero is a **fixed point** of the recurrence — `2cos(θ)·0 − 0 = 0` — so a silenced harmonic costs nothing extra and needs no per-sample branch.
- **Newly active**: seed from the **live phase accumulator**, not from note-on defaults or elapsed time.
- **Already running**: recover the harmonic's true current amplitude and phase algebraically from its existing state plus the **outgoing** angle (still in the not-yet-overwritten coefficient), then rebuild `secondLastSample` for the new angle. `lastSample` is untouched, so the waveform never jumps.

**The phase accumulator is advanced for *all* harmonics regardless of activity**, using cheap arithmetic and no trig, so a dormant harmonic's phase still tracks its real frequency path and can be resumed exactly.

**`frequencyOffset` is a per-harmonic additive Hz shift, not a fundamental shift.** Adding it to the fundamental before the harmonic multiply would keep the series perfectly harmonic at every offset — defeating the control. Applied per harmonic it detunes the series inharmonically, which is the intended effect.

**Mono by construction.** `processBlock()` computes one sample and writes it to every channel; the in-code comment says so. This matches [`docs/plugin-vision.md`](docs/plugin-vision.md) §5's current lean that oscillators stay mono until the mixer output stage.

## History & evolution

**Created 2025-11-01, first committed 2025-11-02** (`0b13e01`, "Added Tab system & started additive generator") in the old repository — but as an **empty stub**: the `.h` and `.cpp` were 11 lines each, a header comment and a `#pragma once`, landing in the same commit as [`OvertoneComponent`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneComponent.md) (see [`docs/human-documentation/src/Generators/OvertoneGenerator/_module.md`](docs/human-documentation/src/Generators/OvertoneGenerator/_module.md)). **The first actual implementation arrives seven weeks later at `8c99041`** (2025-12-21), alongside `Cordic`. That version is barely recognizable: `std::array<float, 256>` phases and volumes, a hardcoded `baseFrequency = 440.0f`, `Cordic::sin()` evaluated per harmonic per sample, **no note or voice concept at all**, output written to channel 0 only, and a phase-wrap bug where both branches subtracted `twoPi`.

### The four implementations

**⚠ This order was corrected 2026-07-26 and now differs from earlier versions of this doc.** It was
previously written as `std::sin` → CORDIC → **Fourier/IFFT** → recurrence, described as the developer's
order of *intent*, with git's disagreement explained away as data loss. **That explanation was an
inference, and it was wrong.** The ChatGPT export dates every step independently (see below), and it
agrees with git exactly: **Fourier/IFFT came last, after the recurrence relation was already working.**
The developer confirmed the correction rather than the recollection.

1. **`std::sin` per harmonic per sample** — rejected on cost: roughly **10 million calls per second** for one 100 Hz note.
2. **CORDIC** — worked and was faster, but only took CPU from about **400% to 300%**. See [`docs/human-documentation/src/Core/Util/Cordic.md`](docs/human-documentation/src/Core/Util/Cordic.md). *(2025-12: threads 12-03 and 12-18→20; commits `8c99041` 12-21, `5c1d917` 12-27.)*
3. **The recurrence relation** — the winner, and what is still here. *(2025-12-25 → 12-31; commit `d726e8c` 12-29.)*
4. **Fourier/IFFT** — tried **after** the recurrence relation and abandoned, rejected on two grounds: the mathematics was beyond what he was willing to build the core generator on without being able to reason about it, and **windowing** — the optimal block size depends on the frequency being generated, with no clean way to carry a partial window across a `processBlock()` boundary. *(2026-01: threads "FFT IFFT Issue" 01-13, "FFT Points Explanation" 01-20, "IFFT Phase Continuity Fix" 01-21; commits `daf07d8` 01-09, `f3a3369` 01-21.)*

**So the shape of the search is not "four candidates, then a winner."** It is: a viability crisis (below),
two attempts at *removing per-sample cost* that landed on the recurrence relation, and then — with a
working implementation already in hand — a **late excursion into a fundamentally different synthesis
method**, which is what the Fourier/IFFT work was. That excursion failing is why the recurrence relation
is not merely the last thing tried but the thing that survived being competed against.

**The pivot has a date: 2025-12-25** — recovered from the ChatGPT export 2026-07-25, and recorded nowhere
else. *(Corrected 2026-07-26: this was previously called the moment "this search actually started," which
the export contradicts — CORDIC was being discussed from **2025-12-03** and was committed **2025-12-21**,
four days before. 12-25 is when the per-sample **computational model itself** was ruled out, i.e. the
pivot that produced the recurrence relation, not the opening of the search.)* Step 1 above was not
abandoned on a quick estimate; he had
**already spent two days optimizing it** — stripping trig, moving to recursive oscillators, adding
normalization and block processing — before establishing that the *computational model itself*, not his
implementation of it, could not carry Harmor-like harmonic counts with polyphony in real time on a
consumer CPU. In his own words at the time:

> "an algorithm that doesn't run on any consumer CPU is flawed when working on a consumer synth. did you
> think I was coding this for a supercomputer? … I specifically asked about performance of this approach
> earlier on and you suggested optimizations, not a redesign."

**This reframes the whole list above.** It is not a survey of four options weighed in advance — it is the
recovery from having optimized inside a model that was never viable, which is why steps 2–3 are both about
*removing per-sample cost* rather than exploring synthesis techniques. (Step 4, the January Fourier/IFFT
excursion, is the one that *does* leave the per-sample model — and it comes after the crisis was already
solved, not during it.) It also explains why
`computeActiveHarmonicCount()`'s frequency-dependent limiting exists at all: the CPU boundary found here
is the thing it defends against.

**A working practice came out of it too**, stated by the developer in that same exchange and still
followed: settle **architecture and feasibility before implementing**, precisely so a design cannot absorb
two days of optimization before revealing it was never going to work. That principle is why this project
grills a design before building it.

**Git's commit order was never wrong — an earlier version of this doc explained it away.** The old repo shows CORDIC (`8c99041`, 2025-12-21 / `5c1d917`, 2025-12-27) → recurrence relation (`d726e8c`, 2025-12-29) → FFT (`daf07d8`, **2026-01-09**) → IFFT (`f3a3369`, **2026-01-21**), with `renderBlockIFFT()` still present at its `HEAD` and the recurrence fields deleted from `ActiveNote`. This doc used to call that ordering **"data loss, not a design reversal"** and assert all four were written in December. **Three independent sources now say otherwise** and agree with each other: git author dates (identical to commit dates — no rebase distortion), the ChatGPT thread timestamps, and the developer's own ruling on 2026-07-26. **The FFT/IFFT work genuinely came last, in January 2026.**

**What data loss *does* explain is the old repo's broken final state** — that part survives. Its `HEAD` sits on the abandoned FFT branch with the recurrence fields stripped from `ActiveNote`, unresolved conflict markers in the header, and the `.cpp` deleted by the last merge. Work moved between a laptop and a desktop; the recurrence implementation did not survive the move intact and had to be **recovered from the ChatGPT threads and reimplemented cleanly** once this repository began. So: git recorded the wreckage of the *ending*, not a scrambled *order*.

> **Worth keeping as a general lesson.** The conflict here was between git and a recollection, and it was resolved by *inventing a mechanism* (data loss) that plausibly explained the discrepancy — which then hardened into documented fact across two docs. The primary source, when finally consulted, backed git. **A reconciliation that no source states is a hypothesis; label it as one.** _(The developer's end-of-December memory was itself accurate — it attaches to the CORDIC + recurrence burst of 12-18→12-31, which the export confirms in detail. It was the *FFT half* that had drifted onto those dates.)_

**The recurrence work was measured, not guessed.** `ScopedTimer` was added in the *same commit* as the recurrence relation (`d726e8c`), alongside inline high-resolution-tick instrumentation bracketing `readSample()` and a per-block `"render time"` log line — i.e. it existed specifically to benchmark this against the CORDIC baseline. It did not survive the migration to this repo.

**At `d01275f` the engine returns in cleaner form**: coefficients and running state promoted `float` → `double` (volumes and phases stay `float`), the harmonic count moved out to [`Constants.h`](docs/human-documentation/src/Core/Util/Constants.md) and **doubled from 256 to 512**, and the `reccuranceCoefficients` typo still present (fixed at `cb3710c`). Parameter IDs changed from ad-hoc strings (`"Harmonic 3 volume"`) to [`ParameterConfigs`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md) helpers.

### The pitch-modulation arc (2026-07-13 → 07-16)

Four commits, each fixing something real, and the abandoned approach is recorded in every case:

- **`e2cb1cb` — unbounded voice growth.** `activeNotes` grew via `push_back` on **every note-on ever played** and was never shrunk on note-off, **reallocating on the audio thread**. Replaced with the fixed pool and oldest-note stealing described above.
- **`ddd39da` — per-read string lookup.** The five tuning parameters were resolved by string on every read. Replaced with atomic pointers cached in the constructor — a direct application of the 2025 "don't read the APVTS per sample" rule.
- **`3e1ac84` — a latent silent-mute bug.** `noteOn()` read harmonic volume/phase *conditionally*, gated by the same Nyquist check as the expensive coefficient math. Harmless while frequency never changed after note-on — but a harmonic that only crossed below Nyquist mid-note would have kept its zero-initialized volume. Fixed by decoupling the cheap unconditional UI-value read from the expensive frequency-dependent state computation.
- **`8cbc7dd` — live retuning plus five correctness bugs found across three rounds of manual testing:**
  1. **"A coefficient swap preserves amplitude" is false** — an assumption the original research doc made and this work initially built on. Working through the angle-sum algebra showed the same two raw samples only reproduce the same amplitude when θ is unchanged; any real retune introduces error that compounds. In `SampleAccurate` mode this was audible within seconds as wandering harmonic volume. Fixed by the algebraic amplitude/phase recovery now in `retuneHarmonics()`. *The general trap: "swapping a coefficient produces no click" (true — the sample never jumps) is a weaker claim than "swapping a coefficient preserves amplitude" (false).*
  2. **`frequencyOffset` folded into the fundamental** — kept the series perfectly harmonic regardless of offset. Moved to the per-harmonic additive shift, with `frequencyOffsetAliasingEnabled` making negative-frequency fold-back an explicit opt-in.
  3. **Reactivated harmonics reset to their note-on phase.** A first fix approximating from elapsed-time-since-note-on **shipped, was tested against a real pitch-bend sweep, and broke**: any harmonic that left and returned mid-sweep landed at a phase uncorrelated with those that never left, because the approximation knows only the *current* frequency and total elapsed time — it has no record of the path taken while dormant. Symptom: a sawtooth turning audibly noisy after any bend. Fixed with the true live accumulator.
  4. **Octave drag sensitivity was 25× too small**, needing thousands of pixels per step. Sensitivity is normalized-value-per-pixel, so a *narrower* range needs a *larger* constant — the opposite of what the in-code comment claiming "finer sensitivity" implied.
  5. **A `frequencyOffset` peak-level swing of up to +13 dB was investigated and confirmed *not* a bug.** RMS stayed flat within 0.02 dB across every offset tested; the offset breaks the default preset's tuned low-crest-factor phase relationship, landing on a different but still-bounded peak. Logged as expected behaviour for a planned output normalizer.

## Open questions / friction with Plugin-vision

- **No envelope, and that is known.** `noteOff()` sets `isActive = false` and the partials stop mid-cycle. There is no VCA, no release, and velocity is `juce::ignoreUnused`. The developer's position: the envelope is **simply not built yet** and the instant cutoff is a **known temporary issue**. A **global AHDSR (five-stage)** is scheduled next. *(The §7/§6.1 drift this entry used to flag was **settled 2026-07-25** and [`docs/plugin-vision.md`](docs/plugin-vision.md) now reads accordingly: **five stages including Hold, everywhere** — because a **fixed-in-place** envelope must be correspondingly flexible — and "global" vs "per-voice" are stated there as **different axes**, identity versus scope, not a contradiction. The anchor AHDSR is global in identity and **per-voice in scope**.)*
- **⚠ `noteOff()` can silence two voices at once (unconfirmed).** It clears `isActive` on **every** slot whose `midiNote` matches, and `allocateNote()` never checks whether that pitch is already sounding. One MIDI note can therefore occupy two slots — reachable with fast repeats or overlapping/sustained MIDI — and a single note-off silences both. Today's instant cutoff keeps the window narrow; **a release phase widens it considerably**, so this is worth resolving alongside the AHDSR rather than after it. Raised from code reading, not yet confirmed by the developer.
- **Voice handling may move to `Core/`** as a separated system rather than each oscillator owning its own — see [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- **`maxNotes` is 32, hardcoded in [`PluginProcessor.h`](docs/human-documentation/src/PluginProcessor.md).** §7 requires it to be a `Constants.h` value *and* user-selectable 1–32 with a default of 8; today 32 is both the ceiling and the fixed pool size.
- **The third array is missing.** The 2025 design specified `Volume`, `Phase`, **`Frequency`** per generator, with data-level effects manipulating them. **Primary source recovered 2026-07-25:** this traces to the project's *inception message* — "Additive synth project vault", **2025-10-26**, the first thing the developer ever wrote about the plugin — which specifies "3 arrays for `Volume[X]`, `Phase[X]` & `Frequency[X]`" and the data-not-audio framing ("this oscilator to look like a wavetable oscilator but internally not generate a sound yet just this data"). So three arrays were the **original intent from day one**, not a later embellishment or a vault-doc transcription error — which is what the discrepancy could otherwise have been. **✅ Why the third was dropped — ANSWERED by the developer 2026-07-25.** Two reasons, both provisional rather than architectural: **(1) to test pure saw setups**, and **(2) there was simply no use for the array in the current algorithm yet.** So `Frequency[]` was **deferred, not rejected** — it is absent because nothing had yet asked for it, not because the design changed its mind.
  - **Carried forward as a live requirement: the plugin must still open by default on a saw wave.** That constraint outlives the missing array and applies to whatever replaces the current defaults — it is not an artifact of the two-array shape. *(Consistent with the current defaults — `ParameterConfigs::harmonicVolumeDefault()` returns `0.67f / (h + 1)`, the 1/n amplitude series of a sawtooth, and `ParameterRegistry::createParameterLayout()` reads it when building the layout.)*
  - **Why the two reasons hang together, technically:** a saw needs only integer-multiple partials at 1/n amplitude, which the derived `fundamental × (h+1) + offset` already produces. A per-harmonic `Frequency[]` only starts earning its keep once partials are detuned away from the harmonic series — i.e. once inharmonic content is wanted, which the demo's remapper effect is what finally forces. Frequency here is derived (`fundamental × (h+1) + offset`), and `frequencyOffset` is explicitly only a partial stand-in — "not to the extent I have in mind for the plugin." The **demo's remapper effect** will edit all three and is what forces the array to exist. *Cost analysis for that work: the recurrence relation itself is **already fully per-harmonic** and needs no change; what breaks is `computeActiveHarmonicCount()`'s monotonic early `break`, and the five-value dirty check, which does not scale to 512 independently editable frequencies — a dirty-flag push from the editor is the obvious replacement for the engine-side poll. Memory cost is +512 doubles per voice.*
- **`SampleAccurate` is capped at host-block granularity** by JUCE's own VST3 wrapper, not by this code — traced and filed in the active plan (Chapter 6.5), awaiting an accept-versus-bypass decision.
- **No oversampling here**, consistent with §18's exemption for additive (partials are computed directly).

## Reference

- `OvertoneEngine(ParameterRegistry&)` — resolves and caches the five tuning parameters' atomic pointers.
- `~OvertoneEngine()` — empty.
- `void prepareToPlay(double sampleRate, int samplesPerBlock, int maxNotes)` — stores the sample rate and sizes the voice pool. `samplesPerBlock` is unused.
- `void clear()` — resets every slot to a default `ActiveNote`.
- `void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&)` — per sample: dispatch any MIDI at that position, run the retune strategy, call `readSample()`, write the result to all channels.
- `void noteOn(int noteNumber, float velocity)` — allocates a slot, resets it, stamps `noteOnSequence`, reads all harmonic volumes/phases unconditionally, then calls `retuneHarmonics()`. **`velocity` is ignored.**
- `void noteOff(int noteNumber)` — clears `isActive` on every slot matching that note number.
- `double readSample()` — sums every active voice's active harmonics through the recurrence, advancing each harmonic's two-sample state and each voice's `samplesSinceLastRetune`.
- `struct ActiveNote` *(private)* — per-voice state: `midiNote`, `frequency`, `isActive`, `activeHarmonicCount`, `noteOnSequence`, `samplesSinceLastRetune`, `frequencyOffsetAtLastRetune`, plus seven `Constants::harmonicAmount`-sized arrays (`volumes`, `phases`, `recurrenceCoefficients`, `lastSample`, `secondLastSample`, `harmonicIsAudible`, `phaseAccumulator`).
- `ActiveNote& allocateNote(int)` *(private)* — first free slot, else the lowest `noteOnSequence`. The argument is ignored.
- `double computeTunedFrequency(int midiNote) const` *(private)* — MIDI note to Hz, then `2^(totalSemitones/12)` where `totalSemitones = octave·12 + semitone + cent/100 + coarsePitch`.
- `int computeActiveHarmonicCount(double) const` *(private)* — counts harmonics below Nyquist, breaking on the first that is not (monotonic in `h`).
- `void retuneHarmonics(ActiveNote&, double newFrequency)` *(private)* — advances all phase accumulators over the elapsed interval at the *old* frequency, then rebuilds each active harmonic's state via the silenced / newly-active / already-running branches described above.
- `bool tuningParametersChanged()` *(private)* — compares the five current values against `lastSeenTuningValues`, updating it.
- `void retuneAllActiveNotes()` *(private)* — retunes every active voice to its freshly computed tuned frequency.
- `struct TuningParameterPointers { octave, semitone, cent, coarsePitch, frequencyOffset }` *(private)* — the cached atomics.
- `std::array<float, 5> lastSeenTuningValues`, `int samplesSinceLastPeriodicRetune`, `ParameterRegistry& registry`, `std::vector<ActiveNote> activeNotes`, `std::uint64_t nextNoteOnSequence`, `double sampleRate = 44100.0` *(private)*.
- `static int roundToInt(float)` *(file-local)* — `std::lround` wrapper used for the integer tuning parameters.

## Source files

**Documents this file:**
- [`src/Generators/OvertoneGenerator/OvertoneEngine.h`](src/Generators/OvertoneGenerator/OvertoneEngine.h)
- [`src/Generators/OvertoneGenerator/OvertoneEngine.cpp`](src/Generators/OvertoneGenerator/OvertoneEngine.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)
