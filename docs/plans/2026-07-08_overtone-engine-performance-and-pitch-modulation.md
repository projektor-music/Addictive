# Overtone Engine Performance & Pitch-Modulation — Research & Design

## Context

This plan exists because two separate threads converged in one conversation: (1) the developer has
been independently learning real-time DSP performance topics — sample-accurate parameter
application (the "Serum 2 calls a parameter every sample" pattern), vectorization/SIMD, sine lookup
tables, and Matt Tytel's ADC21 talk on optimized wavetable oscillators — and wanted these mapped
onto this specific codebase, not left as abstract theory; and (2) `TuningComponent`'s five pitch
parameters are fully built and host-automatable but **completely disconnected** from the audio
engine (`TODO.txt` line 17), which is the concrete, current gap that makes "how would sample-accurate
parameter application actually work here" a real design question rather than a hypothetical one.

Researching the second thread surfaced a real, previously-undocumented bug (Chapter 0) that the rest
of this document's cost reasoning depends on being fixed first, and confirmed there is currently
**zero** smoothing/modulation/per-sample-parameter infrastructure anywhere in this codebase — every
design here is greenfield, not an extension of an existing pattern.

## A note on this plan's format

Per the developer's explicit direction, this plan is a **reference document optimized for reading**,
not an execution checklist — implementation is the developer's own, at their own pace, outside the
usual plan-execution loop. Standard plan conventions (`CLAUDE.md`) call for `- [ ]` checkboxes on
every actionable step; this plan deliberately omits them in favor of prose reasoning, tables, and code
*sketches* (not literal patches) throughout. Chapter 0 is the one exception worth flagging specially:
it names a real, already-existing bug, not a design decision — read it as "this needs fixing
eventually," not as a to-do queued for this plan.

## Status

Research and design complete (2026-07-08). Nothing has been implemented. No further sessions are
scheduled against this plan unless the developer asks for one — treat it as a settled reference to
read from, not a live queue to keep advancing. `docs/plugin-vision.md` still needs the one-line
"sound customization & granular control is a high priority" note added (see Appendix C) — pending,
to be applied once this plan itself is reviewed.

## Files referenced by this research (nothing scheduled to change yet)

- `src/Generators/OvertoneGenerator/OvertoneEngine.h` / `.cpp` — the engine every chapter below reasons about
- `src/Core/Parameters/ParameterRegistry.h` / `.cpp`, `ParameterConfigs.h` — today's flat APVTS wrapper; Chapter 3 sketches an extension
- `src/Graphics/Units/TuningComponent.h` / `.cpp` — the UI already built and waiting to be read by the engine
- `src/PluginProcessor.h` — owns `maxNotes = 32`, calls `prepareToPlay`
- `src/Core/Util/Constants.h` — `harmonicAmount = 512`
- `src/Core/Util/Cordic.h` / `.cpp` — unused, has a known unfixed `cos()` sign bug; referenced in Chapter 1, not touched
- `docs/overviews/2026-07-04_state-color-config-refactor-research-appendix.md` §A.4 — prior CPU-budget analysis this plan builds directly on rather than repeating
- `docs/plugin-vision.md` — pending one-line addition, see Appendix C

---

## Chapter 0 — A bug this whole document's cost math depends on fixing first

`OvertoneEngine::noteOn()` unconditionally `push_back()`s a new `ActiveNote` into `activeNotes` every
time a note is struck. `noteOff()` only flags the note `isActive = false` — it is never erased or
reused. `prepareToPlay(sampleRate, samplesPerBlock, maxNotes)` calls `activeNotes.reserve(maxNotes)`,
but `maxNotes` (32, matching `plugin-vision.md` §5's locked 1–32 polyphony) is **never actually
enforced as a cap anywhere**.

Concretely: every note-on *ever played in the lifetime of the plugin instance* permanently grows this
vector by one `ActiveNote` (≈16.4KB: two `std::array<float, 512>` plus three
`std::array<double, 512>`). A normal play session — thousands of notes over an hour — grows this
vector far past its initial 32-slot reservation, triggering `std::vector` reallocation **on the audio
thread, inside the `noteOn()` call that JUCE's audio callback invokes directly**. That's a real-time-
safety violation independent of any of the optimization discussion below (allocating inside an audio
callback is the canonical thing not to do), and `readSample()`'s cost silently grows with *total notes
ever played*, not concurrently-active notes, since it iterates the whole vector and skips inactive
entries with a per-entry bool check.

This matters here specifically because **every cost estimate in this document (and in the prior
research appendix) assumes a bounded ≤32-voice pool** — that assumption doesn't currently hold. Fix
shape: a fixed-size pool of exactly `maxNotes` slots, populated once, reused via a free-list or
oldest-note-steal on `noteOn()`, with no allocation on the audio thread ever. This should happen
before any profiling or SIMD work in Chapter 4, since it invalidates the baseline otherwise.

---

## Chapter 1 — How the techniques relate: a unifying mental model

### 1.1 Two costs that get conflated, and shouldn't be

Every parameter has two distinct costs:

- **Read cost** — getting its current value. Today this is `apvts.getRawParameterValue(name)->load()`,
  a string-keyed map lookup plus an atomic load, called fresh every time. Once that's changed to a
  cached `std::atomic<float>*` resolved once (a cheap, independent fix worth doing alongside Chapter 0
  regardless of anything else in this plan), read cost drops to ~1-2 cycles. **Reading every parameter
  every sample is basically free** once pointers are cached — there is no real reason to avoid that on
  cost grounds alone.
- **Apply cost** — turning that value into updated DSP state. This is where architectures diverge
  violently, and it's the actual answer to "is sample-accurate parameter application a good idea":

  - **Phase-accumulator + table lookup** (the shape a Wavetable/Basic oscillator naturally takes):
    applying a new frequency is *O(1)* — you change the increment added to a phase counter each
    sample. This is exactly why the Serum-style "call every parameter every sample" pattern is
    affordable there: the thing being called is cheap by construction.
  - **Overtone's two-pole recurrence resonator** (`OvertoneEngine.cpp:127`,
    `y[n] = 2cos(θ)y[n-1] - y[n-2]`): applying a new frequency means re-deriving `2cos(θ)` — a
    `std::cos()` call — for **every harmonic**, because θ is baked directly into the coefficient. This
    is not a constant-time operation; it's *O(active harmonics)*, and each unit of that cost is a trig
    call, not cheap arithmetic.

So "should parameters be applied every sample" has no single project-wide answer — it depends
entirely on the apply cost of the specific parameter group and the specific oscillator architecture
behind it. That's why Chapter 3 designs a per-parameter-*group* strategy rather than a global switch.

### 1.2 Where a sine lookup table actually helps (and where it doesn't, yet)

The JUCE API details your friend described are accurate and directly usable:

```cpp
// Function-eval mode: calls std::sin(x) every sample. Accurate, no table, slower.
osc.initialise([](float x) { return std::sin(x); });

// Lookup-table mode: the second argument (table size) makes juce::dsp::Oscillator build an
// internal wavetable once and read it with linear interpolation per sample. This is the
// efficient path — 128 points is already clean for a plain sine, since interpolation smooths
// the steps between table entries.
osc.initialise([](float x) { return std::sin(x); }, 128);
```

Lower-level alternatives: `juce::dsp::FastMathApproximations::sin(x)` — a polynomial approximation,
very fast, accurate over roughly ±π (you must wrap phase into that range yourself); and
`juce::dsp::LookupTableTransform<float>` — build a table for any function, full control over size,
range, and interpolation.

**Where this actually helps in this codebase today: nowhere yet, and that's worth being precise
about.** `OvertoneEngine::readSample()` — the actual per-sample hot loop — contains zero `sin`/`cos`
calls; it's pure multiply-add (`y = coeff*last - secondLast`). The only trig calls in the entire
engine happen once per harmonic *at `noteOn()`* (worst case 32 notes × 512 harmonics, not
44,100-per-second), and that cost is already dwarfed by the unbounded-vector-growth and
string-keyed-parameter-lookup issues in Chapter 0/§1.1. A sine LUT would not touch Overtone's real
bottleneck, because Overtone's real bottleneck doesn't call `sin`/`cos` per sample at all.

Its real home is the **not-yet-built Wavetable and Basic oscillator types** (`plugin-vision.md` §3) —
both are natural phase-accumulator designs, and a sine LUT (or `FastMathApproximations::sin`, or a
full `LookupTableTransform`) is the standard, correct way to generate a sine cheaply per sample, or to
pre-render the single-cycle tables that seed a wavetable. Keep this tool in your pocket for that work,
not as an Overtone optimization.

### 1.3 Where SIMD helps, and the "float drift" tension is smaller than it first looks

The prior research appendix flagged: "SIMD probably means dropping to float for wider lanes, which
reintroduces the 1.7-second drift problem." True if you chase the widest possible lane count — but
that overstates the actual tension:

- **AVX2 gives 4-wide `double` lanes; AVX-512 gives 8-wide.** Vectorizing the harmonic loop in
  `double` — no precision compromise, no drift risk at all — is a straightforward first step.
  `recurrenceCoefficients`/`lastSample`/`secondLastSample` are already contiguous
  `std::array<double, 512>` storage (already SIMD-friendly layout, structure-of-arrays *per note*,
  worth noting as a genuinely good existing property, not a flaw to fix), and each harmonic's
  recurrence is independent of every other harmonic — embarrassingly parallel. This composes freely
  with the double-precision stability requirement; they are not in tension.
- **Dropping to float for 8-wide lanes is a separate, optional, more aggressive escalation** — worth
  considering only after double-lane SIMD is measured and found insufficient, and only paired with the
  periodic renormalization mitigation the appendix already named (~3 cheap ops every N samples, on a
  coupled/quadrature form).
- **A free structural SIMD-enabler already exists in the code**: because
  `harmonicFrequency = frequency * (h+1)` is monotonically increasing in `h`, the Nyquist-active
  harmonics are always a **contiguous prefix** `[0, activeHarmonicCount)`, never a sparse/masked set.
  Vectorizing therefore needs no per-lane masking — clamp the loop to `activeHarmonicCount` rounded
  down to SIMD width, handle the remainder scalar. This also exposes a wasteful detail independent of
  SIMD entirely: `readSample()` currently recomputes `harmonicFrequency` and re-checks the Nyquist
  bound **every sample**, when `activeHarmonicCount` only actually changes when frequency changes —
  see Chapter 4.

Per the existing appendix's own standing advice, don't spend SIMD effort until Chapter 4's profiling
step says it's a measured problem, not a theoretical one.

### 1.4 The resonator vs. phase-accumulator fork — the actual throughline

This is the one idea connecting the wavetable-oscillator material to the tuning-wiring chapter:

| | Recurrence resonator (Overtone, today) | Phase-accumulator + table lookup (Wavetable/Basic, planned) |
|---|---|---|
| State per harmonic/partial | `lastSample`, `secondLastSample`, `recurrenceCoefficient` | `phase`, `increment` |
| Per-sample cost | 1 multiply-add | 1 add (phase) + 1 table read + interpolation |
| Cost of changing frequency | `cos()` call per harmonic — expensive | O(1) arithmetic — cheap |
| Precision requirement | `double` mandatory (long-sustain drift) | `float` generally fine — phase wraps, no unbounded recurrence drift |
| Sample-accurate frequency modulation | Expensive, needs a deliberate strategy | Native, essentially free |

These two formulations are **mutually exclusive per oscillator engine** — you pick one shape for a
given harmonic/partial, not both. They are **not** mutually exclusive across the plugin: Overtone can
keep the resonator (it's tested, working, and "exact sine, zero interpolation error" is a real,
arguably deliberate quality trait worth not casually discarding) while Wavetable/Basic get built
phase-accumulator-first from day one, since that's the only sane way to build them anyway.

**Bandlimited/mip-mapped wavetable sets** — reasoning from established wavetable-synthesis practice,
**not from the ADC21 talk itself, which I have not watched**: precompute several bandlimited versions
of each cycle, one per octave/frequency range, and pick or crossfade between them based on note
frequency to keep aliasing out of the audible band as notes get higher (this is the standard technique
publicly known from tools in this space, including Tytel's own other public work on Vital's
oscillator). Mip-mapping sits *on top of* the phase-accumulator choice, not as an alternative to it: it
decides *which table* to read; the phase-accumulator + interpolation decides *how* you read any one
table. Cubic/Hermite interpolation (4-point, smoother, the standard commercial choice) vs. linear
(cheaper, more audible artifact at low table resolution) is a separate, composable quality/cost dial on
top of both — `plugin-vision.md` §3's planned "256 frames × 2048/4096 samples" wavetable spec is
already large enough that linear interpolation between frames would likely be adequate even if cubic
is used within a single cycle; this is a detail worth revisiting once Wavetable is actually designed,
not decided here.

### 1.5 Composability summary

| Technique | Composes freely with | Conflicts with | Ordering dependency |
|---|---|---|---|
| Voice-pool fix (Ch. 0) | everything | — | **Must come first** — every other cost estimate here assumes it |
| Cached atomic parameter pointers (§1.1) | everything | — | Cheap, natural to do alongside Ch. 0 |
| `double`-lane SIMD on the harmonic loop | double precision, the Nyquist-prefix property | — | Do only after profiling says it's warranted (Ch. 4) |
| `float`-for-wider-lane SIMD | — | Long-sustain stability, without added renormalization | Only after double-lane SIMD is measured insufficient |
| Sine LUT | Wavetable/Basic's phase-accumulator design | Nothing in Overtone's current hot path to accelerate | Day-one for Wavetable/Basic; not applicable to Overtone as-is |
| Bandlimited mip-mapped tables | Phase-accumulator + LUT, cubic interpolation | — | Only relevant once Wavetable exists |
| Per-parameter-group update strategy (Ch. 3) | everything; the general mechanism the tuning chapter hangs off of | A blanket "sample-accurate everywhere" default is economically risky at Overtone's high-polyphony/high-harmonic-count worst case | Independent of SIMD — a strategy decision, not a low-level performance tweak |
| Resonator → phase-accumulator+LUT reformulation of Overtone itself | — | The current resonator formulation (pick one per engine) | Speculative, long-horizon; build that muscle on Wavetable/Basic first (greenfield, lower risk) before considering porting the working, tested Overtone engine |

---

## Chapter 2 — Wavetable oscillator direction (general knowledge, not the ADC21 talk itself)

Flagged explicitly: I have not watched the referenced talk. Everything below is reasoned from
established, publicly-documented wavetable-synthesis practice (the kind of approach known from
Vital's open-source oscillator code and general DSP literature on bandlimited wavetable synthesis),
offered as a reasonable starting direction for when `plugin-vision.md` §3's Wavetable oscillator type
gets built — not a design to lock in now.

- **Phase-accumulator core, from day one.** A `double`- or `float`-backed phase counter
  `[0, 1)` advanced by `frequency / sampleRate` each sample, wrapping on overflow. This is what makes
  per-sample frequency modulation (pitch bend, vibrato, audio-rate FM if ever routed through the mixer
  matrix) cheap by construction — directly the property Overtone's resonator lacks (§1.4).
- **A mip-mapped table set per wavecycle**, not one table shared across the whole note range. A
  single 2048- or 4096-sample table played back at a high note aliases badly (its harmonics exceed
  Nyquist); the standard fix is precomputing several bandlimited versions of the same cycle — one per
  octave-ish frequency band — generated once at import/factory-set-build time (e.g. via FFT: truncate
  partials above Nyquist for that band, inverse-FFT back to a time-domain table), and picking the
  right one at note-on based on the note's fundamental frequency (or crossfading between two adjacent
  bands right at the boundary, to avoid an audible table-switch artifact on a slow pitch glide across a
  band edge).
  - `plugin-vision.md`'s locked spec (2048 curated wavecycles, later 256-frame × 2048/4096-sample
    multi-frame tables) is a container-format decision, orthogonal to mip-mapping — mip-mapping is
    about how many *bandlimited variants* of a given frame exist, not how many frames a wavetable has.
    Both apply simultaneously in the late-v1 multi-frame design.
- **Interpolation is a separate, composable dial**: linear (cheap, `juce::dsp::Oscillator`'s built-in
  table mode does this) vs. cubic/Hermite (smoother, standard for commercial-quality wavetable
  playback, costs a few more multiply-adds per sample). Worth benchmarking both once real audio is
  running rather than assuming cubic is required — table sizes in the thousands-of-samples range
  (matching the vision's spec) already reduce inter-sample error substantially even with linear
  interpolation.
- **This is a separate oscillator engine from Overtone**, sharing no code with the resonator — the
  natural reuse point across Overtone/Wavetable/Basic is the *parameter-group/update-strategy*
  mechanism from Chapter 3, not the sample-generation core itself, which is architecturally different
  per §1.4.

---

## Chapter 3 — Wiring `TuningComponent` into `OvertoneEngine`

This chapter is intentionally prose-only, no checkboxes — implementation is the developer's own.

### 3.1 The pitch-combination formula

The five registered parameters (`ParameterConfigs.h`) have overlapping ranges and no documented
combination rule today. Based on their parameter *types* — `octave`/`semitone`/`cent` are quantized
ints, `coarsePitch` is a smoothly-automatable float, `frequencyOffset` is a signed Hz value — the
natural reading is: a discrete "where does this oscillator sit" stack (octave/semitone/cent), plus a
separate continuous coarse-tune layer stacked additively on top (mirroring the common
quantized-transpose-plus-continuous-fine-tune pattern seen in other synths), plus an absolute Hz
offset applied *after* pitch-ratio scaling — confirmed with you as additive-Hz specifically because
that's what gives `frequencyOffset` a distinct sonic identity (uneven, inharmonic detuning across the
harmonic series) rather than functionally duplicating `coarsePitch`:

```cpp
double OvertoneEngine::computeTunedFrequency(int midiNote,
                                              int octave, int semitone, int cent,
                                              float coarsePitchSemitones,
                                              int frequencyOffsetHz) const
{
    double baseFrequency = juce::MidiMessage::getMidiNoteInHertz(midiNote); // equal temperament, A4=440

    double totalSemitones = (octave * 12) + semitone + (cent / 100.0) + coarsePitchSemitones;
    double frequencyRatio  = std::pow(2.0, totalSemitones / 12.0);

    return (baseFrequency * frequencyRatio) + frequencyOffsetHz;
}
```

This keeps `octave`/`semitone`/`cent`/`coarsePitch` purely additive in semitone-space (so any of them
can be swept smoothly against each other without discontinuities) and treats `frequencyOffset` as a
genuinely different kind of control. Worth confirming this matches your intent as the first real
implementation step, since it's an inference from parameter types, not something recorded elsewhere.

### 3.2 The central tension, restated for pitch specifically

Reading these five parameters is effectively free once §1.1's cached-pointer fix lands. **Applying** a
new tuned frequency to an already-sounding note means recomputing
`recurrenceCoefficients[h] = 2·cos(2π·frequency·(h+1)/sampleRate)` for up to 512 harmonics — a
`cos()` call each. One genuinely good property survives the resonator formulation and is worth
stating plainly, since the rest of this reads as "everything about retuning is expensive": **retuning
never requires resetting `lastSample`/`secondLastSample`.** Swapping only the coefficient lets the
recursion continue from its current phase and amplitude with no click or discontinuity — the entire
cost of retuning is the `cos()` calls, nothing more. Every strategy below lives entirely within "when
do we pay that cost," never "is a coefficient swap safe."

### 3.3 Candidate update strategies

| Strategy | Mechanism | Cost (order-of-magnitude, 32 voices, 512 active harmonics worst case) | Quality |
|---|---|---|---|
| **Snapshot-at-note-on** (today's behavior for volume/phase) | Read once at `noteOn()`, never again | Zero added cost | No glide, no mid-note retune, no modulation-system integration at all |
| **Block-rate** | Recompute the note's target frequency once per `processBlock()`, refresh *all* active harmonics' coefficients at that cadence | ~344 refreshes/sec at 44.1kHz/128-sample buffers, each refreshing up to 512 harmonics × 32 voices ≈ 5.6M `cos()`/sec worst case | Fast per-refresh (~2.9ms), but pays the full harmonic count every time; possible (likely inaudible) stepping at buffer boundaries |
| **Staggered / round-robin** | One harmonic index per note recomputed per sample, cursor sweeping the full harmonic range over a fixed window (default: 512 samples ≈ 11.6ms) | 1 `cos()` per active note per sample ≈ 32 × 44,100 ≈ 1.4M `cos()`/sec worst case — cheaper in total than block-rate at high harmonic counts | Bounded, predictable per-sample cost regardless of harmonic count; any single harmonic can lag by up to one window (~11.6ms worst case) |
| **True sample-accurate** | Recompute every active harmonic's coefficient every sample | Adds a full `cos()` evaluation (roughly 15–40 cycles, versus the ~3-cycle multiply-add-only cost the existing budget math assumes) to *every* harmonic-per-sample update — at 32 voices × 512 harmonics this reintroduces the appendix's ~6.3B-updates/sec risk, except now as a **persistent per-sample cost** rather than a one-time note-on cost | True glide/vibrato/pitch-FM fidelity — but only provably affordable at low polyphony × low harmonic-count; not safe as a universal default without measurement |

### 3.4 A per-parameter-group strategy registry (the general mechanism)

Following this codebase's established Manager/Factory shape (`docs/conventions.md` — one singleton
owns/vends a canonical collection by key, never parses a file itself) rather than hardcoding a
strategy to pitch specifically, so future modulation-heavy parameter groups can reuse the same
mechanism:

```cpp
// Core/Parameters/ParameterUpdateStrategy.h
enum class ParameterUpdateStrategy { SnapshotAtNoteOn, BlockRate, Staggered, SampleAccurate };

struct ParameterUpdatePolicy
{
    ParameterUpdateStrategy strategy = ParameterUpdateStrategy::SnapshotAtNoteOn;
    int   staggerWindowSamples = Constants::harmonicAmount; // Staggered only
    float smoothingTimeMs = 20.0f;                          // BlockRate/SampleAccurate: target-value glide
};

// Core/Parameters/ParameterGroup.h
enum class ParameterGroup { Pitch, HarmonicVolume, HarmonicPhase };

// Core/Managers/ParameterUpdateStrategyManager.h — pure get/set store, no file parsing (a future
// JSON-driven override, tying into TODO.txt's "configurable constants" idea, would be a separate
// stateless Importer calling setPolicy(), matching how GraphicsImporter/UserSettingsImporter relate
// to their Managers today).
class ParameterUpdateStrategyManager
{
public:
    static ParameterUpdateStrategyManager& getInstance();
    const ParameterUpdatePolicy& getPolicy(ParameterGroup group) const;
    void setPolicy(ParameterGroup group, ParameterUpdatePolicy policy);
private:
    ParameterUpdateStrategyManager(); // seeds sensible defaults
    std::unordered_map<ParameterGroup, ParameterUpdatePolicy> policies;
};
```

`ActiveNote` would gain the state needed to support whichever strategy is active
(`targetFrequency`, `staggerCursor`, `activeHarmonicCount` — the last one is also Chapter 4's hygiene
fix, useful independent of this). A shared `retuneHarmonics(note, newFrequency, firstHarmonic,
lastHarmonicExclusive)` helper does the actual coefficient recompute for a given range, reused by
`noteOn()`, the block-rate path (full range, once per block), and the staggered path (one harmonic,
every sample) alike — so adding a strategy later doesn't mean duplicating the recompute logic, only
the call-site cadence around it.

### 3.5 The recommended path: measure before committing

Rather than picking Staggered as the shipped default on paper, the agreed approach is to **measure
first with real hardware and real patches**, since the theoretical worst-case math (32 voices × 512
harmonics) may not reflect what actually matters in practice — your own current build already
measures around 3% CPU for the whole plugin in Ableton, in the range of (slightly under) comparable
commercial synths on the same system, though that number isn't yet broken down between harmonic
generation specifically and everything else the plugin does.

1. **First, wire correctness regardless of strategy**: implement §3.1's combination formula and read
   all five parameters via Snapshot-at-note-on. This alone closes the `TODO.txt` gap at zero added
   cost and is needed no matter which strategy comes next.
2. **Canary test: make `coarsePitch` alone fully sample-accurate.** It's the natural first candidate —
   the one truly continuous, smoothly-automatable parameter of the five (matching how a future
   modulation-matrix depth would attach to it), and the one a player would most plausibly want to hear
   respond instantly (e.g. twisting it live, or a first pitch-LFO assignment once the mod system
   exists). Recompute the affected harmonics' coefficients every sample for `coarsePitch`'s
   contribution specifically, and measure real CPU cost across a range of polyphony/harmonic-count
   settings — including the actual risk zone the appendix already identified (high polyphony on low
   bass notes, which maximizes simultaneously-active harmonics). This is the point where a proper
   profiler matters — see the flame-graph note in Appendix C, since "3% CPU in Ableton" alone won't
   tell you how much of that is this specific change.
3. **If that holds up, extend the same treatment to the remaining four parameters** and re-measure.
4. **Decide from the actual numbers**, not the theoretical worst case: if full sample-accurate for all
   five tuning parameters holds at realistic-to-worst-case settings, that becomes the shipped default
   for `ParameterGroup::Pitch` and Staggered may not be needed for pitch at all. If it doesn't hold,
   fall back to Staggered (§3.3) as the default — the registry from §3.4 makes that a policy change,
   not a rewrite, which is the actual point of building it regardless of which way the measurement
   goes: future parameter groups (harmonic volume/phase modulation, anything the mod matrix eventually
   drives) will likely need the cheaper strategies even if pitch itself doesn't.

If `SampleAccurate` survives this test as a real shipped option, it raises a genuine follow-up question
not resolved here: **how does a user actually choose a strategy per parameter (or accept whatever the
engine decides)?** That's a UI/UX design question in its own right, not a performance question — noted
in Appendix B rather than answered here.

---

## Chapter 4 — General C++ hygiene opportunities in `OvertoneEngine` (independent of Chapters 0–3)

Small, low-risk, high-clarity fixes worth doing on their own merits, ordered by leverage:

- **Cache parameter pointers once** instead of resolving by string every read (§1.1) — applies to the
  harmonic volume/phase reads today and to however tuning parameters get read in Chapter 3.
- **Stop recomputing `activeHarmonicCount` every sample.** `readSample()` currently recomputes
  `harmonicFrequency = note.frequency * (h+1)` and re-checks the Nyquist bound for every harmonic on
  every single sample, even though `note.frequency` (and therefore the count of harmonics below
  Nyquist) only changes when the note is retuned. Compute it once wherever frequency is set — at
  `noteOn()`, and again inside whichever Chapter 3 retune path ends up shipping — and have
  `readSample()`'s inner loop bound itself to `[0, activeHarmonicCount)` with no per-sample recompute
  or branch. This is free, has zero design risk, and (per §1.3) is also what makes the harmonic loop
  SIMD-friendly later, since it removes the only per-sample branch in the hot path.
- **Existing data layout is already SIMD-friendly and shouldn't be "refactored for cleanliness."**
  `ActiveNote`'s five parallel `std::array` fields are already structure-of-arrays *per note*, which
  is exactly the shape SIMD wants — worth explicitly not touching this in the name of tidiness before
  any vectorization pass.
- **`Cordic.h`/`.cpp`** — hand-rolled, unused, has a known unfixed sign bug in `cos()` (quadrants
  II/IV, confirmed by its own unit test). Not on the critical path for anything in this plan; flagged
  here only so it isn't mistaken for load-bearing utility code if it's ever rediscovered mid-SIMD-work.
  Either fix the sign bug or remove the dead code — not scheduled here.
- **Profile before vectorizing**, per the existing appendix's own standing advice and Chapter 3's
  measure-first approach — don't spend SIMD effort until Chapter 0 is fixed and a real measured
  bottleneck exists.

---

## Appendix A — Feasibility notes: future modulation-system integration

Requested as a light feasibility pass, not a full design — `plugin-vision.md` §4 describes two
separate future modulation systems this plan's mechanism will eventually need to interoperate with:

- **Modulation Panel (control-rate: AHDSR/LFO/step-seq/arp, §4.1)** — once a modulation source can
  target pitch, its output needs to be summed into whatever value Chapter 3's update strategy reads,
  *before* that value reaches `computeTunedFrequency()`. This is naturally a separate "what value"
  layer sitting between raw APVTS reads and the strategy machinery (e.g. a future
  `getModulatedValue(ParameterGroup)` step) — it doesn't change *how often* the engine pushes a new
  value into DSP (that's still the `ParameterUpdateStrategy`'s job), only *what value* it pushes. The
  two concerns compose without touching each other's code.
- **Per-voice vs. shared modulation (§4.1)** — if a future pitch-LFO is per-voice, each `ActiveNote`
  would need its own modulation-source state (e.g. its own LFO phase) in addition to the
  shared-per-group policy. The `staggerCursor` field already sketched in §3.4 lives on `ActiveNote`
  for the same reason (per-note state), so this composes with the existing shape rather than requiring
  a new one.
- **Mixer Matrix (audio-rate FM/AM/RM, §4.2)** is a fundamentally different mechanism — inter-
  oscillator audio-rate signal routing, not a parameter-update-strategy question at all. It would read
  another oscillator's live sample buffer directly, bypassing `ParameterRegistry`/APVTS entirely. Worth
  stating this boundary explicitly now so it doesn't get conflated with the pitch-modulation mechanism
  later: nothing in this plan's `ParameterGroup`/strategy design is meant to carry audio-rate FM.
- **Modulation-arc UI (§6.6)** — displaying a mod arc on a parameter control needs that parameter's
  native-unit range (already available via `ParameterConfigs`' existing min/max constants) plus its
  currently-modulated value (the same "what value" layer from the first bullet). No new infrastructure
  beyond what's already sketched appears to be required here, but this is a shallow pass, not a
  verified design — worth a real look once the Modulation Panel itself is actually being planned.

## Appendix B — Open follow-ups, not resolved here

- **UI/UX for choosing a per-parameter (or per-parameter-group) update strategy**, if Chapter 3's
  canary test shows `SampleAccurate` is viable and worth exposing as a real user-facing choice rather
  than an internal decision. Not designed here — flagged as its own future design pass.
- **Profiling infrastructure.** Deciding Chapter 3's canary test result needs real per-region CPU
  attribution, not just whole-plugin DAW CPU meters — a flame-graph-style profiling capability inside
  the existing test system (`run_pluginval.py`/`run_screenshot_tests.py`/`run_null_tests.py`'s sibling
  tooling) would directly serve this plan's own measure-first approach and any future performance work
  beyond it. Not designed here; noted as a real, recurring need.
- **Global tuning reference (A4=440Hz) / the Global key-scale concept** (`plugin-vision.md` §17, still
  OPEN) — §3.1 deliberately keeps `juce::MidiMessage::getMidiNoteInHertz()`'s hardcoded equal-
  temperament baseline untouched. Revisit only once/if that concept gets its own dedicated pass.

## Appendix C — Documentation actions

- **`plugin-vision.md`**: add a note that sound customization and granular control are a high
  development priority for this synth — the developer's own framing, and consistent with why
  `TuningComponent` carries five separate pitch parameters instead of a simpler single detune control.
  Pending — to be applied as a direct small edit once this plan is reviewed (out of scope for plan-mode
  itself).
- **`docs/conventions.md`**: once Chapter 3 is actually implemented, the `ParameterUpdateStrategyManager`
  Manager/Factory-shaped registry (§3.4) should get a line in the "Component and config architecture" →
  general Manager/Factory pattern section, since it's a non-Graphics use of that same established
  pattern — worth recording as precedent for future non-UI Managers.
- **`docs/glossary.md`**: once built, add entries for `ParameterGroup`, `ParameterUpdateStrategy`, and
  the read-cost/apply-cost distinction (§1.1) — this plan is the first place any of that vocabulary is
  defined.
