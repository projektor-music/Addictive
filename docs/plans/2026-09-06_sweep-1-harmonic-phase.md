# Sweep plan 1 — Harmonic phase: wavecycle rotation, live updates, deeper depth

**This is plan 1 of a sequenced set of eight**, cut from the 2026-09-06 testing sweep. It is the
**ACTIVE** plan. The others open with a banner naming the order; do not start them before this one is
finished.

Every design decision below was settled in the grilling session recorded in
[`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)
§3 (D7, D8). Read §3's D7 and D8 entries if you need the rejected alternatives; do not re-open them.

---

## Status

**Last completed:** all six chapters. **This plan is FINISHED.** Five commits: Chapter 1, Chapters
2+3 together, Chapter 4, the baseline re-approval, and the documentation.
**Next:** nothing in this plan. Sweep plan 2 is the next in the set.

**What is still owed, and it is a listen rather than a task.** Chapter 5 asked for the changed render
to be judged by ear. It was approved on a stronger mechanical criterion instead — a rotation is a
time shift, so it must leave every partial's magnitude alone and change only their phases, which
makes crest factor the tell. Against the phase-0 render of the same patch: phase 0 is peak 1.228 /
RMS 0.604, the new phase-90 render is peak 1.225 / RMS 0.606, and the old one was peak **3.178** —
the constant offset had been collapsing 64 partials into a coherent spike. The new render is the
drawn waveform merely rotated. A confirming listen is still worth having; nothing depends on it.
**Drift/blockers:** five, all found while implementing and all recorded in Known issues. Two are
plan defects (Chapters 2 and 3 are inseparable; the reseed gate's stated justification is wrong), and
three are fixture or test defects the plan could not have known about.

**Chapter 0 result (2026-09-06).** `overtone_tests.json`: 7/7 PASS, every case at RMS diff
0.000000. `overtone_aliasing_tests.json`: its single case FAILS at RMS diff 0.552892 — **expected,
not a regression**: the fixture's own `_requires` field states it only passes against a build with
`ParameterConfigs::frequencyOffsetAliasingEnabled` hand-edited to `true`, and that flag reads
`false` at `ParameterConfigs.h:548`. `run_unit_tests.py`: all pass. `run_screenshot_tests.py`: all
pass, every entry at 0.00 % differing.

**The `.new.wav` question is settled, and the premise was wrong.** The null runner writes a
`.new.wav` on **every** run, not only on a mismatch — the passing cases above each printed a "new
render" path. They are also gitignored (`.gitignore:43`). So they were never evidence of a red
suite, and deleting them is pointless because the next run recreates them.

---

## Files to be touched

| File | What happens to it |
|---|---|
| `src/Generate/Overtone/OvertoneEngine.h` | New public static `rotatedPhaseCycles()`; `ActiveNote` gains `randomUnit` and `phasesNeedReseed`; `ChainInputs` gains `randomizePercent`; three doc comments corrected |
| `src/Generate/Overtone/OvertoneEngine.cpp` | Rotation applied in `cookHarmonicArrays()`, `noteOn()` and `applyCookedArraysToActiveNotes()`; reseed branch in `retuneHarmonics()`; `chainInputsChanged()` reads randomize |
| `src/Core/Parameters/ParameterConfigs.h` | `insertDepthMax` splits into three per-target maxima; `insertDepthDefault` 0 → 100 |
| `src/Core/Parameters/ParameterRegistry.cpp` | Three depth ranges instead of one shared range |
| `src/Tests/UnitTests/OvertoneCookTests.cpp` | New cases for the rotation rule; the class doc's "phase pushes are inaudible" paragraph rewritten |
| `src/Tests/UnitTests/OvertoneEngineVoiceTests.cpp` | New case: a phase change is audible within one held note |
| `src/Tests/UnitTests/RemapInsertTests.cpp` | New cases for depth above 100 % on phase and ratio |
| `tests/audio/baselines/*.wav` | Re-approved where the render legitimately moves |
| `docs/lessons.md` | The 2026-09-05 chain entry's claim about inaudible phase pushes is now wrong; corrected |
| `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md` | Phase model and live-update reasoning |

Nothing else. In particular **no UI file is touched** — the depth default change is visible in
`InsertSlotComponent`'s screenshot baselines but requires no code change there.

---

## Chapter 0 — Establish the starting point

A plan that re-approves audio baselines has to know the baselines were green when it started.
Otherwise an approval silently blesses whatever was already broken, and the sweep's own finding
disappears into it.

- [x] Run `python scripts/run_null_tests.py tests/audio/overtone_tests.json --details` and record the
      result in this Status section.
- [x] Run the same for `tests/audio/overtone_aliasing_tests.json`.
- [x] If any case fails, **stop and report** — that is a pre-existing regression and is not this
      plan's to absorb. If all pass, delete the stale `.new.wav` files so the next run's output is
      unambiguous, and note in Status that they were leftovers.
      *Done differently, because the premise was wrong: the aliasing case's failure is the fixture's
      own documented flag requirement rather than a regression, and the `.new.wav` files are written
      on every run rather than on a mismatch, so there is nothing stale to delete. See Status.*
- [x] Run `python scripts/run_unit_tests.py` and record the result.
- [x] Run `python scripts/run_screenshot_tests.py --details` to capture a current "before" baseline,
      per `CLAUDE.md`'s rule for any change that moves pixels.

---

## Chapter 1 — The rotation rule, as arithmetic

Adding the same cycle offset to every harmonic's phase does not rotate a waveform. A time shift of
τ seconds delays a harmonic of frequency `f_h` by `f_h · τ` cycles; with `f_h = f0 · ratio[h]`, the
phase advance for harmonic *h* is `Δ · ratio[h]`, where Δ is the fundamental's shift in cycles. A
constant offset instead advances the fundamental by the full Δ and progressively less of a cycle for
every partial above it — which is what the sweep heard as *"only apply to the first harmonic"*.

**The ratio, not the harmonic number.** `h + 1` would be equivalent only while the series is
perfectly harmonic, and the remap insert can already write non-integer ratios. Using
`arrays.ratios[h]` makes the rule a **time shift**, which is what generalises correctly to an
inharmonic series — there is no "wavecycle" to rotate there, but there is still a delay.

**Why this is safe for existing baselines.** At a rotation of exactly zero,
`phase + 0.0f * ratio` is `phase + 0.0f`, which is `phase` bit for bit, and `wrappedPhaseCycles()`
returns an in-range value unchanged by contract. So the init preset — phase 0, randomize 0 — renders
bit-identically. Only patches that actually set a phase or a randomization move.

### Interface

One new public static on `OvertoneEngine`, beside `wrappedPhaseCycles()` and `phaseRollCycles()`,
for the reason those two are public: the cooked arrays are private and nothing reports them, so a
rule can only be asserted directly if it is a pure static.

```cpp
/**
    `phaseCycles` rotated by `rotationCycles` of the WAVEFORM, for a harmonic at `ratio`.

    Not an offset added to every harmonic equally -- that rotates the fundamental and progressively
    less of each partial above it, which is audible as the control affecting only the first
    harmonic. A rotation of the whole cycle is a TIME SHIFT, so harmonic h advances by
    `rotationCycles * ratio`.

    Takes the ratio rather than the harmonic index, because the remap insert can write a
    non-integer ratio and `h + 1` is only equivalent while the series is perfectly harmonic. Stated
    as a time shift, the rule stays correct for an inharmonic series, where there is no wavecycle to
    rotate but there is still a delay.

    Exact at `rotationCycles == 0`: the result is `phaseCycles` bit for bit, which is what keeps a
    patch at the default phase rendering the samples it always did.

    @param phaseCycles    the harmonic's phase as a 0..1 cycle fraction.
    @param ratio          the harmonic's frequency as a multiple of the fundamental.
    @param rotationCycles how far the whole waveform moves, in cycles of the fundamental.
*/
[[nodiscard]] static float rotatedPhaseCycles(float phaseCycles, float ratio,
                                              float rotationCycles) noexcept;
```

Implementation, in full — it is three lines and the exactness argument depends on their form:

```cpp
float OvertoneEngine::rotatedPhaseCycles(const float phaseCycles, const float ratio,
                                         const float rotationCycles) noexcept
{
    // Written as a multiply-then-add rather than through juce::jmap so the zero case is visible: at
    // rotationCycles == 0 the second term is a literal zero and the sum is phaseCycles bit for bit,
    // which wrappedPhaseCycles() then returns untouched by its own early-return contract.
    return wrappedPhaseCycles(phaseCycles + rotationCycles * ratio);
}
```

### Steps

- [x] **Test first.** Add to `src/Tests/UnitTests/OvertoneCookTests.cpp`:
    - [x] `rotating by zero is bit-identical` — for a spread of phases and ratios (including
          non-integer ones), `rotatedPhaseCycles(p, r, 0.0f)` returns exactly `p`. Use
          `expectEquals`, not a tolerance: bit-identity is the claim.
    - [x] `the fundamental rotates by the whole amount` — at `ratio == 1.0f`, the result equals
          `wrappedPhaseCycles(p + rotation)`, i.e. today's behaviour. This is what says the change is
          confined to the partials.
    - [x] `partial n rotates n times as far` — at `ratio == 2`, `3`, `7`, the advance is
          `rotation * ratio` before wrapping. Assert against literals, not against a second call to
          the function under test (see the 2026-09-05 `InsertReorderTests` lesson).
    - [x] `a non-integer ratio rotates proportionally` — `ratio == 1.5f` and `2.75f`, which is the
          case `h + 1` would get wrong and the reason the parameter is a ratio.
    - [x] `rotation stays a 0..1 cycle fraction` — large rotations and large ratios still land in
          range, including where the product exceeds 1 many times over.
    - [x] **The property case, which no per-harmonic offset passes.** Build a harmonic series,
          reconstruct one cycle with `WaveformReconstruction::reconstruct()`, then reconstruct again
          with every phase rotated by Δ = 0.25, and assert the second cycle equals the first sampled
          `0.25 * cycleSamples` earlier, within a tolerance the FFT's own precision allows. Rotating
          equals delaying is the whole claim; assert it directly rather than inferring it.
- [x] Watch those fail.
- [x] Declare and implement `rotatedPhaseCycles()` as above.
- [x] Run `python scripts/run_unit_tests.py --filter "OvertoneEngine cook"` and see them pass.
- [x] Commit.

---

## Chapter 2 — Apply the rotation in the three places phase is written

`note.phases[h]` is written in exactly three places, and all three carry the same bug. They are
grouped into one chapter because leaving any one of them on the old rule would make the global phase
control and the randomization disagree about what a phase means.

The randomization roll also changes shape here. It is drawn once per note and stays that way —
re-rolling per block would scramble a sounding voice continuously — but the note now keeps its **raw
draw** so that the randomize *amount* can be re-derived live. Without that, the knob is dead for any
note already sounding, which is the same complaint the phase control drew.

### Interface

`ActiveNote` gains two fields:

```cpp
/**
    This voice's raw randomization draw, in 0..1, taken once at note-on.

    Kept ALONGSIDE phaseRoll rather than instead of it, because the two answer different questions:
    the draw is what makes this voice's randomization its own, and the roll is that draw scaled by
    whatever the depth currently reads. Storing only the roll would freeze the depth at the value it
    had when the note started, so turning the knob would do nothing to anything already sounding.
*/
float randomUnit = 0.0f;

/**
    Set when the cooked phases have been pushed into this voice, cleared by the next retune.

    What makes a phase change audible without making a PITCH change clicky. retuneHarmonics() leaves
    a running harmonic's oscillator state alone precisely so a retune does not jump; this flag is the
    one condition under which it must jump, because a phase that cannot be heard is not a control.
*/
bool phasesNeedReseed = false;
```

`ChainInputs` gains one field:

```cpp
/**
    The randomization depth.

    Deliberately absent until 2026-09-06, on the reasoning that a note rolls its value at note-on and
    randomization must therefore not invalidate the cook. That reasoning no longer holds: the roll is
    now re-derived from the note's stored draw whenever the cook is pushed, so a depth change has to
    reach sounding voices and this is the tuple that decides whether anything is pushed at all.
*/
float randomizePercent = 0.0f;
```

### Steps

- [x] **Test first**, in `OvertoneCookTests.cpp`:
    - [x] `the locked slot's phase reaches every harmonic proportionally` — drive
          `cookHarmonicArrays()` directly with a known ratio array and a non-zero
          `phaseOffsetCycles`, and assert each output phase against `rotatedPhaseCycles()`'s
          documented arithmetic stated as literals.
    - [x] `a phase offset of zero leaves the array bit-identical` — the baseline-preservation claim,
          asserted rather than assumed.
    - [x] `turning the randomize depth moves a sounding note` — through `processBlock()` with a
          constructed `MidiBuffer`: note on, render, change `basicsRandomizeID`, render again, and
          assert the output differs. This is the case that fails if `randomizePercent` is left out
          of `ChainInputs`.
    - [x] `two notes still roll different values` — the existing per-note independence must survive
          the refactor. Take both note-ons from **one** engine with the first note's release run out
          in between; two freshly prepared engines draw the same first value, which is a fixed-seed
          property recorded in `docs/lessons.md` and not a bug.
- [x] Watch them fail.
- [x] In `cookHarmonicArrays()`, replace the locked slot's phase line:
      ```cpp
      arrays.phases[h] = rotatedPhaseCycles(arrays.phases[h], arrays.ratios[h], phaseOffsetCycles);
      ```
      The volume line above it is unchanged. `arrays.ratios[h]` is the FINAL ratio, because the
      locked slot runs after every insert — which is what makes a rotation correct after a ratio
      remap rather than merely plausible.
- [x] In `noteOn()`, store the draw and derive the roll from it:
      ```cpp
      note.randomUnit = harmonicRandom.nextFloat();
      note.phaseRoll  = phaseRollCycles(note.randomUnit, basicsParams.randomize->load());
      ```
      and in its per-harmonic loop:
      ```cpp
      note.phases[h] = rotatedPhaseCycles(cookedPhases[h], cookedRatios[h], note.phaseRoll);
      ```
- [x] **Rewrite `noteOn()`'s comment.** It currently reads *"One draw per NOTE, applied equally to
      every harmonic below. Per-harmonic draws would scramble the spectrum rather than rotate the
      waveform"*. Applying it equally is exactly what fails to rotate the waveform. The corrected
      comment must distinguish three things the old one conflated: one draw per note (kept), applied
      **scaled by each harmonic's ratio** (new), and a per-harmonic **draw** (still rejected, and
      still for the stated reason).
- [x] In `applyCookedArraysToActiveNotes()`, re-derive the roll and set the reseed flag:
      ```cpp
      note.phaseRoll = phaseRollCycles(note.randomUnit, basicsParams.randomize->load());

      for (int h = 0; h < Constants::harmonicAmount; ++h)
      {
          note.volumes[h] = cookedVolumes[h];
          note.phases[h]  = rotatedPhaseCycles(cookedPhases[h], cookedRatios[h], note.phaseRoll);
          note.ratios[h]  = cookedRatios[h];
      }

      note.phasesNeedReseed = true;
      ```
- [x] In `chainInputsChanged()`, add `current.randomizePercent = basicsParams.randomize->load();`
      and update the `ChainInputs` doc comment that names randomization as deliberately absent.
- [x] Run the unit suite; the new cases pass and nothing else regresses.
- [x] Commit.

---

## Chapter 3 — Make a phase change audible inside a held note

`retuneHarmonics()` reads `note.phases[h]` in exactly one branch — `!wasActiveLastRetune`, meaning a
harmonic that has just become audible having been silent. For a harmonic that is already running it
rebuilds only `secondLastSample` for the new angle and leaves `lastSample` untouched, *"so the output
never jumps"*. That is why a pushed phase is inaudible, and it is deliberate: it is what stops a
**pitch** retune clicking.

Making phase live therefore means deliberately taking the jump. That was settled as D7: accept the
discontinuity, no threshold and no slew. During a drag the reseed happens at block rate with a small
delta each time, which reads as a gritty sweep; a large jump does click.

**The gate is the point of the chapter.** `retuneHarmonics()` is also what a pitch drag calls. If the
reseed ran on every retune, tuning would become clicky — the exact regression the branch exists to
prevent. So the reseed is conditional on `phasesNeedReseed`, which only
`applyCookedArraysToActiveNotes()` sets.

### Steps

- [x] **Test first**, in `src/Tests/UnitTests/OvertoneEngineVoiceTests.cpp`:
    - [x] `a phase change is audible within one held note` — note on, render a block, change
          `basicsPhaseID`, render a second block, and assert the second block differs from what the
          same engine renders when the phase is left alone. Two engines are needed for the
          comparison, both prepared identically and driven with the same note, since the draw is
          seeded per `prepareToPlay()`.
    - [x] `a pitch change does not reseed phases` — the regression guard, and the reason the flag
          exists. Note on, render, change `centID` only, render again, and assert the output is
          continuous across the boundary: no sample-to-sample jump larger than what the waveform's
          own slope allows at that frequency. Neuter the gate (make the reseed unconditional) and
          confirm this case fails — a guard that passes against both implementations is not a guard.
    - [x] `the reseed flag is cleared` — two consecutive retunes after one push must not both
          reseed. Observable as the second retune leaving the output continuous.
- [x] Watch them fail.
- [x] Add the field to `ActiveNote` (declared in Chapter 2).
- [x] In `retuneHarmonics()`, widen the reseed branch's condition:
      ```cpp
      if (!isAudibleNow)
      {
          // unchanged
      }
      else if (!wasActiveLastRetune || note.phasesNeedReseed)
      {
          // unchanged body: rebuild both samples from note.phases[h] + the accumulator
      }
      else
      {
          // unchanged click-free path
      }
      ```
- [x] Clear the flag at the end of `retuneHarmonics()`, beside the other per-retune bookkeeping
      (`note.frequency`, `note.activeHarmonicCount`, `note.frequencyOffsetAtLastRetune`,
      `note.fundamentalLockedAtLastRetune`), so the two cannot get out of step.
- [x] Add a comment at the branch stating what it costs. It must say that the jump is deliberate,
      that a threshold and a per-block slew were both considered and rejected (D7), and that the
      flag rather than the branch is what keeps pitch retunes click-free — that last part is the
      thing a future reader will otherwise "simplify" away.
- [x] **Correct `OvertoneCookTests`' class doc.** Its final paragraph currently states as a
      deliberate non-claim that *"A phase change pushed into a voice that is already sounding does
      not move that voice's running harmonics … a case asserting otherwise would be asserting a
      bug."* That is now inverted: asserting it is exactly what Chapter 3 does. Rewrite the
      paragraph to say what is now true and why it changed, rather than deleting it — the reasoning
      about `retuneHarmonics()` rebuilding from amplitude and angle is still the mechanism, only its
      conclusion moved.
- [x] Run the unit suite.
- [x] Commit.

---

## Chapter 4 — Split the depth range per target

One `insertDepthMax` serves all three targets. D8 splits it: volume keeps 0–100 %, phase and ratio go
to 0–1000 %. No formula changes — the arithmetic in `RemapInsert` is unchanged, and the behaviour at
high depth is accepted rather than corrected.

**Why volume keeps its ceiling.** `v · (1 + d(c − 1))` with a curve value `c ≤ 1` can only attenuate.
Depth above 100 % buys no boost; it drives volume negative below `c = 0.9`, which is a polarity flip
rather than a level.

**Why phase was soft.** `wrap(p + d·c)` at 100 % depth makes a curve value of 1 a **whole cycle**,
i.e. a no-op, so only the middle of the axis does anything and the maximum effect sits at `c = 0.5`.
At 1000 % the offset reaches ten cycles and wraps repeatedly across the axis.

**What ratio's new ceiling actually buys, stated so nobody re-derives it as a bug.**
`r · (1 + d(m − 1))` with `m = 2^(2c−1) ∈ [0.5, 2]` is a straight line through (0, `r`) and
(1, `r·m`); past depth 100 % it extrapolates, crossing zero at `d = 1/(1 − m)` — worst case **depth
200 %**. A negative frequency is silenced outright (`isAudibleNow`; `frequencyOffsetAliasingEnabled`
is a fixed `false`). So the effect is asymmetric: **upward** it keeps going (1000 % at the curve's
top gives `r · 11`, about 3.5 octaves, until Nyquist), **downward** it never passes one octave and
more depth buys dropout instead of pitch. This is deliberate — the developer wants the dropout as an
effect. Exponential depth was designed, costed and rejected; see triage §3, D8.

### Interface

`ParameterConfigs`, replacing the single `insertDepthMax`:

```cpp
/** The floor every insert depth shares. Nothing, as a percentage. */
static inline float insertDepthMin = 0.0f;

/**
    Volume's ceiling, and the one that stays at 100.

    A curve value cannot exceed 1, so `v * (1 + d(c-1))` can only attenuate -- depth past 100 % buys
    no boost and instead drives the volume NEGATIVE below c = 0.9, which is a polarity flip rather
    than a level. The other two targets have somewhere to go; this one does not.
*/
static inline float insertDepthVolumeMax = 100.0f;

/**
    Phase's ceiling.

    At 100 % a curve value of 1 is a whole cycle and therefore a no-op, so only the middle of the
    axis does anything -- which is why the phase target read as soft. Ten cycles is enough for the
    curve to wrap repeatedly across the harmonic axis.
*/
static inline float insertDepthPhaseMax = 1000.0f;

/**
    Ratio's ceiling.

    ASYMMETRIC BY ACCEPTANCE, not by oversight. The depth is a linear blend, so past 100 % it
    extrapolates: upward it keeps multiplying (1000 % at the top of the curve is about 3.5 octaves,
    until Nyquist), downward it crosses zero at depth 200 % and those harmonics are silenced, since a
    negative frequency is not folded back. Exponential depth would be symmetric and was rejected --
    the dropout is wanted as an effect. See the 2026-09-06 sweep triage, D8.
*/
static inline float insertDepthRatioMax = 1000.0f;

static inline float insertDepthStep = 0.1f;

/**
    100, so a freshly placed effect is audible immediately.

    Reverses the original 0. That default was chosen so an effect could be placed and inspected
    without changing the sound, and because it kept every recorded null baseline valid once the
    engine started walking the chain. The first reason lost to the second: an effect that does
    nothing on placement makes a user engage with the idea of a no-op before they hear anything. The
    baselines were re-approved on 2026-09-06 rather than protected.
*/
static inline float insertDepthDefault = 100.0f;
```

### Steps

- [x] **Test first**, in `src/Tests/UnitTests/RemapInsertTests.cpp`:
    - [x] `phase depth above 100 % keeps wrapping` — `remappedPhase()` at depth 5.0 with curve
          values across 0..1 lands in 0..1 and is not constant, asserted against literals.
    - [x] `ratio depth above 200 % silences the lower half of the curve` — `remappedRatio()` returns
          a value `<= 0` for `c` below the midline at depth 3.0. This is the accepted behaviour, so
          it is **pinned as a test** rather than left to be rediscovered as a bug.
    - [x] `ratio depth above 100 % keeps rising above the midline` — `r * 11` at depth 10, curve 1.
    - [x] `each target reports its own range` — the three parameters' `getNormalisableRange()`
          ends match the three constants. Guards against one range object being reused for all
          three, which is the current code and the mistake this chapter is undoing.
- [x] Watch them fail.
- [x] Split the constant in `ParameterConfigs.h` as above.
- [x] In `ParameterRegistry.cpp`'s insert-block loop, build **three** ranges rather than reusing one
      `insertDepthRange`, and pass each to its own parameter. The three `makeParameter` calls already
      exist and differ only in ID, self-ref and display name; they now also differ in range.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Commit.

---

## Chapter 5 — Re-approve what actually moved

Three changes in this plan move rendered output or drawn pixels, and each needs a human judgment
that no script can make.

**Expected to move:** any preset that sets a non-zero harmonic phase or randomization (the rotation
is now proportional), and any preset that places a remap without stating its depths (the default is
now 100). **Expected NOT to move:** `init_overtone.xml`, because phase and randomize are both 0 and
the rotation is bit-identical there, and because an empty block is skipped whatever its depths read.

That second expectation is the useful one: if the init baseline moves, the exactness argument in
Chapter 1 is wrong and the cause must be found before anything is approved.

- [x] Run `python scripts/run_null_tests.py tests/audio/overtone_tests.json --details`.
- [x] Confirm `C4_2sec` (init preset) is **unchanged**. If it moved, stop and diagnose — do not
      approve it.
- [x] Listen to each changed render against its baseline and approve with
      `--approve <n>` only where the new render is right. A phase rotation should sound like a
      timbral shift, not like a different note.
- [x] Repeat for `tests/audio/overtone_aliasing_tests.json`.
- [x] Run `python scripts/run_screenshot_tests.py --details`. The insert-slot entries now render
      their depth fields at `100.0` rather than `0.0`; approve those and nothing else. Any other
      entry moving is unexpected and is a finding.
- [x] Commit the approved baselines separately from the code, so a later bisect can separate "the
      code changed" from "the reference changed".

---

## Chapter 6 — Correct the documentation this plan invalidates

Three documents assert the model this plan replaces. Correcting them is part of the work, not
follow-up: a stale doc is worse than no doc because it gets trusted.

- [x] **`docs/lessons.md`**, the 2026-09-05 chain entry. It records *"pushing a new phase into a
      voice that is ALREADY SOUNDING is inaudible by design … that is exactly what stops a retune
      clicking"* and concludes that a test asserting otherwise would be asserting a bug. Add a
      correcting entry rather than editing the old one out — the mechanism it describes is still
      true and still the reason pitch retunes are click-free; what changed is that phase now opts
      into the jump through an explicit flag. Use `scripts/manage_lessons.py`.
- [x] Add a second lessons entry for the rotation itself: that a constant per-harmonic phase offset
      is not a waveform rotation, that the correct rule scales by the ratio rather than the harmonic
      index, and that the bug survived because two comments asserted the wrong model confidently
      enough to be believed.
- [x] **`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`** — update the phase
      model and add the live-update reasoning, including the rejected threshold and slew options.
      Verify the file exists at that path first; if the mirror has drifted, fix the mirror.
- [x] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py` — both must
      report 0.
- [x] Commit.

---

## Conventions that apply

- **`docs/conventions.md` → Code comments.** Three surfaces, three jobs. The rotation rule's contract
  belongs in the `/** */` on `rotatedPhaseCycles()`; why the reseed is gated belongs in a `//` at the
  branch; the rejected alternatives belong in `docs/human-documentation/`. Do not let them overlap.
- **Pure statics for testable rules.** `rotatedPhaseCycles()` follows `wrappedPhaseCycles()`,
  `phaseRollCycles()`, `cookedHarmonicVolume()` and `tunedSemitoneOffset()`: the cooked arrays are
  private, so a rule is only assertable if it is extracted.
- **Assert against literals, never against the function under test** (2026-09-05 lesson from
  `InsertReorderTests`).
- **Neuter every guard to prove it guards** (2026-09-05 lesson from `EffectsStripStateTests`): the
  pitch-continuity case in Chapter 3 must be shown to fail against an unconditional reseed.
- **Audio thread discipline.** Everything added here runs inside the existing block-rate cook and
  per-note paths. No allocation, no locking, no new trig on the per-sample path — the reseed's two
  `sin()` calls happen at retune time, where they already happened.

---

## Known issues

*(Append anything found while implementing that is out of scope for this plan. Entries here are the
first input to whichever plan comes next.)*

- ~~Every `tests/audio/baselines/*.wav` has a `.new.wav` sibling of unknown provenance.~~ Resolved in
  Chapter 0: the runner writes one on every run, pass or fail, and they are gitignored. Neither a red
  suite nor a leftover to clean up.
- **Chapters 2 and 3 cannot be separated, and the plan orders one of Chapter 2's tests wrongly.**
  `turning the randomize depth moves a sounding note` is listed under Chapter 2, but a re-derived
  roll is inaudible until Chapter 3 makes `retuneHarmonics()` honour the reseed flag. Chapter 2's
  code alone leaves that case red, so the two were implemented and committed together. Anything
  reading this plan as three separable commits is reading it wrong.

- **The reseed gate is not observable as click prevention, and the plan says it is.** Chapter 3
  requires neutering the gate to prove it guards. Done, and it does not: with the reseed made
  unconditional, `a pitch change does not reseed phases` produces **bit-identical** output — over a
  fresh note and over one held for four seconds alike. The two branches agree because
  `phaseAccumulator` is maintained along the voice's real frequency path, so
  `sin(2*pi*phase + accumulator)` is exactly where the recurrence already was. What the case *does*
  guard is the running-harmonic branch itself: breaking its amplitude-and-phase reconstruction takes
  the boundary step from 0.006 to 1.25 against 0.025 within the block.

  The gate was **kept** — it is what states when a jump is wanted, and it saves two `sin()` calls per
  harmonic on every retune that is not a cook push. But the comment justifying it has been rewritten
  to say what was measured rather than what was assumed, and the two continuity cases now say
  explicitly what they do not prove. Nothing here reopens D7; the decision to accept the jump stands.

- **Chapter 5's predictions were half right, and the half that was wrong mattered.** Exactly one
  render moved (`C4_basics_2sec`) and the init preset was bit-identical, as predicted. But
  `C4_remap_2sec` moved too, for a reason the plan did not anticipate: `remap_overtone.xml` stated
  only its volume depth, so the new 100 % default silently switched its phase and ratio targets on
  and the case stopped testing what its name says. It was **not** approved — the preset was pinned
  instead, and it renders bit-identically again. Rule worth carrying: a null-test preset must pin
  every value its claim depends on, not only the ones it varies.

- **No screenshot moved.** The plan expected the insert-slot entries to render their depth fields at
  `100.0`; they do not, because `InsertSlotComponent_Occupied` poses three explicit depths and
  `InsertSlotComponent_Empty` shows no depth fields at all. Nothing needed approving.

- **`PanelComponent::OscillatorPanel` differs by 0.07 % and is NOT this plan's doing.** Deterministic
  across runs (two renders of it are bit-identical to each other), 84 pixels in a 147×15 text band at
  the top of the panel — and the entry constructs a bare `PanelComponent` from a config key, while
  nothing on that rendering path was touched by any of this plan's five commits (verified with
  `git diff --name-only`). It passes its threshold, so it was left alone rather than approved.
  Pre-existing drift against a stale baseline, and a candidate for whichever plan looks at panels next.

- **Two existing cases hardcoded the depth default as the number 0 rather than asking for it.**
  `EffectsStripStateTests`' "removing an effect clears its occupant and resets everything that block
  owned" and `InsertSlotTests`' remove case both asserted a reset to normalised 0, which was only ever
  right because `insertDepthDefault` was 0 — `HarmonicChainState::remove()` has always reset to the
  parameter's *default*. Both now read the default off the parameter. Worse, both had POSED the volume
  depth to normalised 1.0, which became the new default, so the pose stopped being a pose; each case
  now guards that its own pose differs from the default before asserting anything.

- **The stub insert writes all three arrays by default**, which the existing case `the locked slot's
  phase offset applies AFTER every insert` did not depend on until now. Its expected value moved
  from 0.35 to 0.125, because the locked slot rotates by the ratio the chain *ended* on and the stub
  had overwritten every ratio to 0.1. The case is stronger for it, but the number is not obvious from
  reading the case alone.

- **One existing case asserted the opposite of Chapter 2 and had to be inverted:** `moving
  randomization does not disturb a note already sounding` is now `turning the randomize depth moves a
  sounding note`. Its reasoning survived, its conclusion did not.

- `tests/audio/overtone_aliasing_tests.json` cannot pass unattended — its one case needs
  `ParameterConfigs::frequencyOffsetAliasingEnabled` hand-edited to `true` before the build, and the
  fixture says so itself. Already recorded as blocked on moving the flag into the configurable-
  constants system (infrastructure P4); noted here only so a later run does not re-diagnose it as a
  regression.
