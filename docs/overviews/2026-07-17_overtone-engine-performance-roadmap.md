# Overtone Engine — Performance Roadmap

**Source.** This doc captures Appendix D of `docs/plans/2026-07-13_overtone-pitch-modulation-implementation.md`
(a follow-up conversation held 2026-07-13, right after that plan was written, before any of it was
implemented) plus the perf/UX-shaped entries from that same plan's "Known issues" section. Extracted here
so the analysis survives once that plan is archived per its own lifecycle rules (finished plans are never
auto-moved, but aren't kept open-ended either). Nothing here has been scheduled as a plan's checkboxes —
this is a snapshot of open architectural/performance questions for whichever future plan tackles Overtone
engine performance, in the same spirit as `2026-07-04_future-architecture-snapshot.md` for UI.

---

## 1. Why a phase-accumulator redesign doesn't apply to Overtone as-is

A phase accumulator is the standard single-oscillator design: track one scalar `phase`, advance it by
`frequency / sampleRate` each sample (wrapping at 1.0), read the waveform via table lookup or `sin()`.
Frequency and the generated sample are fully decoupled — retuning is an O(1) increment change, no trig
call needed. This is the natural fit for the not-yet-built Wavetable/Basic oscillator types
(`docs/plugin-vision.md` oscillator chapter), and it's the source of the "sample-accurate retuning is
basically free" intuition that sparked the pitch-modulation plan's original research.

**It doesn't map onto Overtone's current engine.** Overtone doesn't use a phase accumulator — each
harmonic is a two-pole recurrence, `y[n] = 2cos(θ)·y[n-1] - y[n-2]`. That recurrence is also a cheap way
to generate an exact sine per sample (one multiply-add, no table, no interpolation error), but it buys
that cheapness by baking frequency directly into the coefficient — there's no separate phase variable to
retarget. Retuning necessarily means recomputing `2cos(θ)`, i.e. a trig call per harmonic. This is the
root cause of the cost breakdown below.

Rebuilding Overtone as 512 independent phase-accumulators instead of 512 resonators is architecturally
possible and would make retuning free — but it's a full swap of the generation strategy for a working,
tested engine (trading exact-sine/no-table for table-lookup-plus-interpolation), not a tweak. Filed as
"speculative, long-horizon — build that muscle on Wavetable/Basic first," same conclusion the original
research doc reached.

## 2. Worst-case cost breakdown (32 voices × 512 active harmonics, current unoptimized code)

Rough, back-of-envelope, not measured — real numbers depend on compiler codegen, cache behavior, and how
many harmonics/voices a given patch actually uses simultaneously. Useful for relative comparison, not as
a hard spec.

| Cost center | What it does | Cycles/sample (worst case) |
|---|---|---|
| Audio generation (`readSample()`) | 32×512 = 16,384 harmonic recurrence updates, scalar multiply-add | ~33,000–49,000 |
| Parameter read (dirty-check, every sample regardless of strategy) | 5 cached atomic loads + 5 float compares | ~10–20 (negligible) |
| Retune apply (`retuneHarmonics()`, only when a tuning param actually changed) | 32×512 = 16,384 `std::cos()` calls | ~246,000–655,000 |

Two very different regimes fall out of this: with parameters static, retune-apply cost is ~zero (the
dirty-check gate means it never fires) and the engine is ~100% audio generation. With parameters changing
every sample (continuous `SampleAccurate` modulation at worst-case polyphony), retune-apply cost is
**roughly 5–15x larger than audio generation itself** — it dominates everything else the engine does.
This is why `SampleAccurate` was treated as "economically risky without measurement" during design.

## 3. Optimization levers and targets per cost center

- **Audio generation** — FMA (fusing the recurrence's multiply+subtract into one instruction) plus
  double-lane SIMD across the harmonic loop (AVX2, 4-wide double; the loop is already SIMD-ready —
  contiguous structure-of-arrays, no masking needed thanks to the Nyquist-prefix property
  `activeHarmonicCount` maintains). Realistic target: **~10,000–15,000 cycles/sample (~3x)**, no precision
  compromise.
- **Parameter read** — already at the floor once cached atomic pointers exist (built in the
  pitch-modulation plan's Chapter 1). Nothing further worth doing here; it's a rounding error next to the
  other two centers regardless.
- **Retune apply — the standout finding.** `cos((h+1)θ)` for consecutive harmonics obeys the same
  Chebyshev angle-recurrence identity Overtone's own resonator already exploits for audio generation:
  `cos((n+1)θ) = 2cos(θ)·cos(nθ) - cos((n-1)θ)`. That means **one** `std::cos()` call per note per retune
  is enough to seed all 512 harmonics' coefficients — the remaining 511 come from cheap multiply-subtracts,
  not trig calls:
  ```cpp
  const double c1 = std::cos(angularFrequencyOfFundamental); // the ONLY std::cos() call
  const double k  = 2.0 * c1;                                  // = recurrenceCoefficients[0]

  double prev2 = 1.0;  // cos(0*theta)
  double prev1 = c1;   // cos(1*theta)
  recurrenceCoefficients[0] = k;

  for (int h = 1; h < activeHarmonicCount; ++h)
  {
      const double next = k * prev1 - prev2;   // cos((h+1)*theta), exact
      recurrenceCoefficients[h] = 2.0 * next;
      prev2 = prev1;
      prev1 = next;
  }
  ```
  Exact, not an approximation — reseeded from a real `std::cos()` call at every retune, so error doesn't
  compound across retunes the way the long-sustain audio-thread drift problem does (even float would be
  adequate here, though there's no reason not to keep double). Combined optionally with SIMD across the
  (up to 32) voices — each voice runs the same recurrence independently, just with a different `θ` —
  realistic target: **~50,000–65,000 cycles/sample (~6–10x)**, bringing retune-apply cost down to roughly
  the same order of magnitude as an optimized audio-generation loop, rather than 5–15x larger than an
  unoptimized one.
  - This doesn't eliminate the *phase* re-initialization (`std::sin(phaseRadians)`) needed for harmonics
    newly crossing into the active range — that's a different per-harmonic value (`phases[h]`) unrelated
    to `θ`'s recurrence, and typically only a small subset of harmonics per retune, so it stays cheap
    regardless.
  - `juce::dsp::FastMathApproximations::cos()` (or a SIMD-vectorized polynomial approximation) is a
    fallback/complementary lever if the recurrence trick alone isn't sufficient in practice — but given the
    recurrence trick already removes ~511/512 of the transcendental calls, it's likely unnecessary.

## 4. Related deferred/open items (carried from the pitch-modulation plan's Known Issues)

- **`Staggered` `PitchUpdateStrategy` (round-robin, one harmonic retuned per sample) was designed but not
  built.** It doesn't reduce how often a parameter is read (already free via cached pointers) — it reduces
  how often the expensive per-harmonic `cos()` re-derivation happens, by spreading up to 512 recomputes
  across a ~512-sample window instead of doing them all at once, trading a bounded per-sample cost for
  allowing individual harmonics to lag the target frequency by up to one window (~11.6ms). Worth building
  once `SampleAccurate`/`Periodic` are measured and a cheaper-but-still-live option is wanted for
  high-polyphony/high-harmonic-count cases.
- **No profiling/benchmarking infrastructure exists yet.** Once `SampleAccurate` vs. `Periodic` (and later
  `Staggered`) exist side by side, a real profiling pass comparing them at realistic polyphony/
  harmonic-count settings is the natural next step before trusting any of the cycle estimates above.
- **No user-facing (or config-file-facing) way to choose a `PitchUpdateStrategy` or voice-stealing policy
  yet** — both are hardcoded constants by deliberate choice, written as small, self-contained decision
  points (`allocateNote()`, the strategy `switch` in `processBlock()`) specifically so a future selector
  doesn't require hunting the logic down. UI/UX for choosing a strategy is its own unresolved design
  question.
- **Global tuning reference (A4=440Hz) is still hardcoded** via `juce::MidiMessage::getMidiNoteInHertz()`.
  Untouched by design. *(Update 2026-07-22: the Global Scale grilling pass has since happened — vision §8,
  S1–S5 — but it covered key/scale/mode + interval-list scale content only and **deliberately did not touch
  the A4 reference frequency**. So A4=440 is not "handled" by the scale pass; it stays a separate open item,
  vision §23.)*

## 5. Recommended order, once this work is picked up

Measure `SampleAccurate` vs. `Periodic` at realistic settings first → if `SampleAccurate`'s cost is still a
concern, apply the Chebyshev-recurrence optimization first (it directly attacks the dominant cost center
identified above) before reaching for SIMD or `Staggered`.
