# Overtone Audio Path — Implementation Plan

## Context

This is **Plan A of three** carved out of the known-issues burndown
(`docs/plans/2026-08-09_known-issues-burndown.md`) during the grilling session of 2026-08-19. That
burndown collected 27 open items whose only shared property was *where they were found*. The grill
ruled that provenance is not a design principle, and split the items **by subsystem**, so each
resulting plan owns one area of the code and one verification instrument.

This plan owns `OvertoneEngine` and is verified by **null tests plus unit tests**. Its three items are
the only ones in the burndown that can change what comes out of the plugin's audio output.

**Sequencing (ruled 2026-08-19):** the full burndown is completed **before the next feature
implementation** — it is treated as an extension of the closed codebase-cleanup plan, not as work to
be interleaved with features. The order is **A (this plan) → B (UI contract, tooling, tests) → C (menu
scroll lag)**. This plan is first because its scope is bounded to one file, its null-test instrument
already exists and is proven, it contains the only hard real-time rule violation in the burndown, and
it clears the ground directly in front of the AHDSR work that follows the burndown.

**Why the AHDSR keeps being mentioned below:** two of the three items get *worse* when a release phase
exists. Today every voice cuts instantly, which hides both the note-off defect and the stale-state
trap. Fixing them now means the AHDSR is designed against correct voice semantics instead of inheriting
broken ones.

### Provenance and authority

Each item traces to an entry in the burndown, which traces in turn to the closed cleanup plan. **This
plan is self-contained and is the sole authority on all three items** — what to do, and why. Every
reason the burndown recorded for these items has been carried into the chapters below, along with the
decisions the grill added on top.

**The burndown is archived provenance, not a companion document.** Once it moves to `docs_old/` it
falls under the standing rule: never read from or act on `docs_old/` content without asking first.
Nothing in this plan requires it, and a chapter that seems to need it is a gap in *this* file to be
filled by asking, not by opening the archive.

---

## Status

> # ✅ THIS PLAN IS COMPLETE — all three chapters done, 2026-08-20.
>
> **Do not start B1, B2 or C from this line alone.** The order out of the 2026-08-19 grilling session
> is **A → B1 → B2 → C**; A is this file and is now finished, so **B1 is next**. All four plans carry
> the same date, so `CLAUDE.md`'s "most recently touched is active" rule cannot tell them apart —
> B1's own ⛔ banner needs clearing before it becomes the active plan. All four complete before the
> next feature implementation.
>
> Per `CLAUDE.md`, this file **stays in `docs/plans/`** until the developer reviews it and moves it
> manually. Its "Known issues" section below is the first input to whatever plan comes next.
>
> **Chapter 1 — `noteOn()` allocation.** Two commits: the engine fix (pointer arrays resolved in the
> constructor, `noteOn()` reading through them, three doc comments corrected), then the verification
> harness (`src/Tests/AllocationCounter.h`/`.cpp` and
> `src/Tests/UnitTests/OvertoneEngineAllocationTests.cpp`). `noteOn()` performs **zero** heap
> allocations, and a unit test holds it there permanently.
>
> **Chapter 2 — note-off voice semantics.** One commit: `noteOff()` releases exactly one voice, the
> oldest-triggered one still sounding on that pitch, plus its header contract, the
> `ActiveNote::midiNote` staleness invariant, and `src/Tests/UnitTests/OvertoneEngineVoiceTests.cpp`.
> Voice count is observed by rendering a **lockstep reference engine** rather than by adding a
> test-only accessor.
>
> **Chapter 3 — sine-sign recovery.** One commit: `std::copysign` against the recomputed outgoing
> harmonic frequency, the rewritten body comment, the Nyquist-bound contract on
> `computeActiveHarmonicCount()`, and the first-ever regression coverage of the fold-back path
> (`tests/presets/aliased_overtone.xml`, `tests/audio/overtone_aliasing_tests.json`,
> `tests/audio/baselines/C4_aliased_1sec.wav`).
>
> **Verification at close.** Three default null baselines bit-identical (RMS diff 0.000000) after
> every chapter; full unit suite green; `check_comments.py` at 0 across 110 files. Each of the two
> new guards was validated by watching it fail: restoring the old `noteOff()` fails the stacked voice
> case, and reverting the `copysign` fails the aliasing case at RMS diff 1.105820.
>
> **The one gap, deliberate and ruled.** `tests/audio/overtone_aliasing_tests.json` only passes in a
> build with `ParameterConfigs::frequencyOffsetAliasingEnabled` hand-edited to `true`; at the shipped
> `false` it fails at RMS diff 0.552910. That is why it is a separate file from the default suite.
> Unattended coverage is blocked until the flag moves into `Constants.h` under P4 — see Chapter 3's
> implementation note for why wiring it to `UserSettingsManager` was rejected.
>
> **Drift found across the plan:** only Chapter 1's, which said `noteOn()` builds 2048 strings from
> 1024 volumes and 1024 phases. `Constants::harmonicAmount` is **512**, so it is 1024 strings from
> 512 + 512. Chapters 2 and 3 matched the code exactly — every line number they cited still pointed
> at what they claimed.
>
> **Verification caveat for anyone re-running this:** `run_unit_tests.py` does not exist (it is Plan
> B2's Chapter 1.1), so the unit suite must be run by invoking `tests/bin/Debug/Addictive_Tests.exe
> unittest` directly, after `run_null_tests.py` has built the target.

---

## Files to be touched

**Source**
- `src/Generate/Overtone/OvertoneEngine.h` — two pointer arrays (Ch1); `noteOff` contract (Ch2)
- `src/Generate/Overtone/OvertoneEngine.cpp` — constructor resolution + `noteOn` reads (Ch1);
  `noteOff` rewrite (Ch2); `sinOld` sign recovery (Ch3)

**Tests**
- `src/Tests/UnitTests/` — **new file** for the allocation-counting harness (Ch1) and its
  `noteOn` case; **new file or existing** for the note-off voice-semantics cases (Ch2)
- `tests/audio/overtone_tests.json` — one new case with aliasing enabled (Ch3)
- `tests/audio/baselines/` — one new baseline `.wav` (Ch3)
- `tests/settings/` — possibly a new settings JSON if the aliasing flag is reachable that way
  (**it is not today** — see Ch3's note; the flag is a compile-time `inline bool`)

**Docs**
- `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md` — design reasoning for all three
- `docs/lessons.md`, `docs/conventions.md` — per the standing maintenance rules
- `docs/structure.md` — only for the new test files

---

## Chapter 1 — `noteOn()` must not allocate on the audio thread

`noteOn()` is called from `processBlock()`, i.e. on the audio thread, and it currently builds **1024
`juce::String` objects** per note-on. `ParameterConfigs::harmonicVolumeID(h)` and `harmonicPhaseID(h)`
each construct a string by concatenation, and `juce::String` has **no small-string optimisation** —
`StringHolderUtils::createUninitialisedBytes()` is a plain `new char[]`. So every one of those 1024
calls heap-allocates, and each is followed by a string-keyed map lookup.

**This is the same defect `ddd39da` already fixed, left half-done.** That commit resolved the *five*
tuning parameters into cached atomic pointers in the constructor, precisely to stop per-read string
lookups. The 512 harmonic volumes and 512 harmonic phases never got the same treatment. The pattern
to follow therefore already exists in this class, in the form of `TuningParameterPointers`.

> **Corrected during implementation (2026-08-19).** This chapter originally said 2048 strings from
> 1024 volumes and 1024 phases. `Constants::harmonicAmount` is **512**, so it is 512 + 512 = 1024
> strings per note-on. The defect and the fix are unchanged; only the magnitude was overstated 2×.

**Design pattern:** resolve-once-at-construction, read-through-pointer. **Systems touched:**
`ParameterRegistry`'s raw-pointer accessor and `OvertoneEngine`'s note allocation. **Contract after
this chapter:** `noteOn()` performs zero heap allocations, and a unit test enforces that permanently.

### Why the constructor, and why not `prepareToPlay()`

Both were considered. The constructor wins on evidence, not preference:

- **Every parameter already exists by then.** `ParameterRegistry`'s constructor builds the APVTS with
  `createParameterLayout()` in its member-initialiser list, and that function creates all 1024 harmonic
  volume and phase parameters in one loop over 512 harmonics (`ParameterRegistry.cpp:52`). So by the time any
  `ParameterRegistry` exists at all, every parameter exists. `OvertoneEngine` takes the registry by
  reference, so the pointers are resolvable the moment the engine is constructed.
- **APVTS parameters are never re-created** during a processor's lifetime, so the "what if the registry
  is rebuilt" concern the burndown raised is not a live hazard. If that ever changes, it invalidates
  the existing `TuningParameterPointers` in exactly the same way — it is one problem, not a new one.
- **`ddd39da` set the precedent**, and keeping both resolutions in the same place means one rule to
  remember rather than two.

### Why the arrays live on the engine, not on `ActiveNote`

The pointers are identical for every voice — they address parameters, not per-voice state. Storing them
on `ActiveNote` would duplicate ~8 KB per voice for no benefit and would have to be re-populated on
every allocation. They belong to the engine.

### Steps

- [x] Add to `OvertoneEngine.h`, next to `TuningParameterPointers`:

  ```cpp
  /**
      Every harmonic's volume and phase atomic, resolved once by name in the constructor.

      Indexed by harmonic, so harmonicVolumePointers[h] addresses the parameter named by
      ParameterConfigs::harmonicVolumeID(h). Engine-wide rather than per-voice: the values are
      identical for every ActiveNote, and noteOn() runs on the audio thread where the
      string-keyed lookup these replace would allocate.
  */
  std::array<std::atomic<float>*, Constants::harmonicAmount> harmonicVolumePointers {};
  std::array<std::atomic<float>*, Constants::harmonicAmount> harmonicPhasePointers {};
  ```

- [x] Populate both in the `OvertoneEngine` constructor, beside the existing `tuningParams`
  resolution:

  ```cpp
  for (int h = 0; h < Constants::harmonicAmount; ++h)
  {
      harmonicVolumePointers[h] = registry.getRawParameterPointer(ParameterConfigs::harmonicVolumeID(h));
      harmonicPhasePointers[h]  = registry.getRawParameterPointer(ParameterConfigs::harmonicPhaseID(h));

      jassert(harmonicVolumePointers[h] != nullptr);
      jassert(harmonicPhasePointers[h]  != nullptr);
  }
  ```

  The assertions matter because `getRawParameterPointer()` returns `nullptr` for an unknown name, and a
  silent `nullptr` here would become an audio-thread crash on the first note rather than a failure at
  construction.

- [x] Replace the body of `noteOn()`'s harmonic loop (`OvertoneEngine.cpp:258-262`):

  ```cpp
  for (int h = 0; h < Constants::harmonicAmount; ++h)
  {
      note.volumes[h] = harmonicVolumePointers[h]->load();
      note.phases[h]  = harmonicPhasePointers[h]->load();
  }
  ```

- [x] Update `noteOn()`'s doc comment if it makes any claim about cost or threading that this changes.
  Three places needed it, not one: `noteOn()`'s own block said "Allocates: see the class block", the
  class block's threading section listed `noteOn()` as *the exception* that allocates, and the
  constructor's block claimed it caches only the five tuning parameters.

### Verification — count allocations, do not time

**Ruled 2026-08-19: the measurement is an allocation count asserted to be zero, not a timing figure.**
The reasoning is that `Addictive_Tests` builds **Debug** (`tests/bin/Debug/`), so any wall-clock number
it produces comes from unoptimised code and is not comparable to anything a user would experience —
quoting it in a doc would be quoting fiction. An allocation count is build-independent, is exactly the
claim being made, and unlike a timing figure it keeps working as a **permanent regression guard**: the
day someone reintroduces a `juce::String` build into `noteOn()`, the test fails instead of quietly
costing performance.

- [x] Build a scoped allocation counter for the test target. Sketch:

  ```cpp
  namespace AllocationCounting
  {
      inline std::atomic<bool> enabled { false };
      inline std::atomic<int>  count   { 0 };
  }

  // Global operator new/delete replacement, test target only.
  void* operator new (std::size_t size)
  {
      if (AllocationCounting::enabled.load(std::memory_order_relaxed))
          AllocationCounting::count.fetch_add(1, std::memory_order_relaxed);

      if (void* p = std::malloc(size))
          return p;

      throw std::bad_alloc();
  }

  void operator delete (void* p) noexcept { std::free(p); }
  ```

  Implementation notes, all of which will bite if skipped:
  - **MSVC needs the sized and array forms too** (`operator new[]`, `operator delete(void*, std::size_t)`,
    `operator delete[]`), or it will mix a replaced `new` with a non-replaced `delete`.
  - **Enable only inside the measured scope.** A global override is process-wide; leaving it on means
    counting JUCE's own startup allocations. An RAII guard that sets `enabled` on construction and
    clears it on destruction is the right shape.
  - This is genuinely new machinery for this codebase. If it proves troublesome, the fallback is to
    assert on a proxy the harness can already see rather than to switch to timing.

  **Built as `src/Tests/AllocationCounter.h` / `.cpp`. It did not prove troublesome — the fallback was
  not needed.** Three things the sketch did not anticipate, all of which would have failed silently:
  - **The over-aligned forms need replacing too**, not just the sized and array ones. MSVC's default
    `operator new(size_t, align_val_t)` services an `alignas` type through `_aligned_malloc` *without*
    calling the scalar `operator new`, so an over-aligned allocation would slip past the guard — a
    **false pass**, which is the one failure mode a regression guard must not have. Done MSVC-only,
    since `_aligned_malloc`/`_aligned_free` are its spelling of that pair.
  - **`enabled`/`count` must be constant-initialised.** `operator new` runs during static
    initialisation and from the CRT itself, so a counter needing dynamic init would be read before it
    existed. `inline std::atomic` gets this for free — the converting constructor is `constexpr`.
  - **`expect`/`expectEquals` must stay outside the counted scope**, because they build `juce::String`s
    for their failure messages and count themselves. Read `getCount()` into a local inside the scope,
    assert on the local outside it.

  Kept process-wide rather than `thread_local`: reading TLS from inside `operator new` on MSVC has
  early-startup risk that cannot be cheaply compile-checked here, and the asymmetry is favourable — a
  stray count from another thread can only cause a false *failure*, never a false pass.

- [x] Add the unit case: construct an engine, `prepareToPlay()`, then measure exactly one `noteOn()`
  call inside the guard and expect **zero** allocations.
  - Landed as `src/Tests/UnitTests/OvertoneEngineAllocationTests.cpp`, with **two** deviations from
    this line, both strict supersets of it. **Two note-ons are measured, in separate scopes** — the
    first covers the cold path where any one-time init inside the call would show, the second the
    steady state; measuring only one leaves whichever it is not ambiguous. And a **second test case
    self-checks the harness**: a silently-disabled counter reports zero, which is indistinguishable
    from the passing result, so without it a broken guard would turn the whole assertion into false
    confidence. It builds the same `juce::String` the old `noteOn()` did and expects a non-zero count.
    Now a convention — see `conventions.md` → Testing.
- [x] **Verify**: null tests bit-identical. This must change *no* audio — the same values are read
  through a different mechanism, so any diff is a bug in the change, not an improvement.
  *All three overtone baselines passed at RMS diff 0.000000, every window peak diff 0.000000.*
- [x] **Verify**: unit suite green, including the new case. *Full suite run: "All tests passed", exit
  0, and both new cases confirmed present in the output rather than silently skipped. Null tests
  re-run after the harness landed and still bit-identical, which also confirms routing the whole test
  binary's allocations through the replacement broke nothing.*
- [x] Commit the engine fix. **Split into two commits during implementation**, against this chapter's
  original single-commit shape: the engine change is verified by the null tests on its own, and the
  allocation counter is genuinely new machinery whose own commit should not be reviewed as one diff
  with a DSP change.
- [x] Commit the harness and its test.

**Note on verification, for whoever runs this next:** `run_unit_tests.py` does not exist — it is
Plan B2's Chapter 1.1 — so the unit suite was run by invoking `tests/bin/Debug/Addictive_Tests.exe
unittest` directly, after `run_null_tests.py` had built the target. Until B2 lands, that is the only
way to check this chapter's guard still holds.

---

## Chapter 2 — One note-off must release exactly one voice

`noteOff()` (`OvertoneEngine.cpp:267-274`) loops over every slot and clears `isActive` on **all** of
them whose `midiNote` matches, with no `break`. `allocateNote()` (`:187-199`) meanwhile **ignores the
pitch entirely** — line 189 is literally `juce::ignoreUnused(noteNumber)` — and returns the first
inactive slot. Nothing anywhere checks whether a pitch is already sounding.

**This was recorded as unconfirmed. The grill confirmed it by construction on 2026-08-19:**

```
1. noteOn(60)   -> allocateNote returns slot 0     slot0: midiNote=60, isActive=true
2. noteOn(60)   -> allocateNote returns slot 1     slot1: midiNote=60, isActive=true
                   (no check that pitch 60 is already sounding)
3. two slots are now simultaneously active on pitch 60
4. noteOff(60)  -> loops every slot, no break
                -> clears isActive on BOTH
```

One note-off, two voices silenced. Reachable from any overlapping same-pitch MIDI — trivially drawn in
a piano roll, and entirely legal MIDI.

**`OvertoneEngine.h:174-175` already anticipates the fix**: *"`noteNumber` is ignored; it is kept
because a smarter policy would want it."* This chapter is that smarter policy arriving.

**Design pattern:** explicit voice selection by age, replacing an implicit match-all. **Systems
touched:** the voice pool and the MIDI dispatch path in `processBlock()`. **Contract after this
chapter:** each note-off releases exactly one voice, note-ons and note-offs pair in arrival order, and
no lookup ever matches on `midiNote` without also testing `isActive`.

### The chosen semantics — FIFO, oldest first

**Ruled 2026-08-19: a note-off releases the oldest still-sounding slot for that pitch, then stops.**

Three candidates were weighed. FIFO won because it pairs each note-off with the note-on that preceded
it in arrival order, which is what overlapping notes in a piano roll imply and what most polysynths
do; because it reuses `noteOnSequence`, which the engine already maintains for voice stealing; and
because it stays correct once the AHDSR exists — the older voice rings out while the newer one keeps
sustaining.

**Rejected, and why:**
- **LIFO / newest-first** — pairs one-for-one just as well, but under the AHDSR it starts releasing
  the note the player just struck while holding the older one, which reads as wrong to a player.
- **Refuse to double-allocate** (return the already-sounding slot from `allocateNote`) — the strongest
  invariant, since it makes the bug unrepresentable rather than handled, and it would leave `noteOff`
  safe unchanged. Rejected because a second note-on would then retrigger and reset the sounding
  voice's phase, so same-pitch notes could never layer — a mono-per-pitch model, adopted by accident
  rather than chosen.
- **Keep killing every match, and document it as intended** — rejected because under the AHDSR a fast
  repeat would cut both the previous note's ring-out and the new note.

**Worth knowing:** today FIFO and LIFO are audibly near-identical, because there is no release phase —
both cut instantly, and two same-pitch voices differ only in phase. The choice was made for the code
that comes next, not for what can be heard today.

### The stale-`midiNote` invariant

`noteOff()` never resets `midiNote`; it only clears `isActive`. So a released slot keeps its pitch.
That is harmless today, and **the grill ruled it must stay that way** — resetting `midiNote` on release
looks like cheap hygiene but would have to be undone when the AHDSR arrives, because a *releasing*
voice's pitch is exactly what voice-stealing, legato, and same-note-restrike all need to know.

The fix is therefore to make the **match** state-explicit rather than to scrub the state: every lookup
tests `isActive && midiNote == n`, never `midiNote` alone.

### Steps

- [x] Rewrite `noteOff()`:

  ```cpp
  void OvertoneEngine::noteOff(int noteNumber)
  {
      ActiveNote* oldest = nullptr;

      for (auto& note : activeNotes)
      {
          // isActive is part of the match, not a filter applied afterwards: a released slot keeps
          // its midiNote on purpose, so matching on pitch alone would also find voices that were
          // already let go.
          if (!note.isActive || note.midiNote != noteNumber)
              continue;

          if (oldest == nullptr || note.noteOnSequence < oldest->noteOnSequence)
              oldest = &note;
      }

      if (oldest != nullptr)
          oldest->isActive = false;
  }
  ```

- [x] Write `noteOff()`'s contract into the header — that it releases exactly one voice, the
  oldest-triggered one for that pitch, and that a pitch with no sounding voice is a no-op.
- [x] Record the invariant at `ActiveNote::midiNote`'s declaration: it is **stale on an inactive slot
  by design**, and must never be matched without `isActive`.

### Verification — the unit test is the only possible guard

**This cannot be caught by manual testing.** Ableton, the DAW used for manual testing on this project,
**does not send a second note-on for a pitch without an intervening note-off**, so the defect and any
future regression of it are both invisible to hands-on play. That makes the automated test the sole
guard rather than a supplement, and it is why these cases are worth more than their size suggests.

- [x] Drive the cases through **`processBlock()` with a constructed `juce::MidiBuffer`**, not by
  calling `noteOn`/`noteOff` directly. Calling the methods directly would prove the voice bookkeeping
  works while proving nothing about the MIDI path that actually reaches it.
- [x] Cases to cover:
  - Two note-ons on one pitch, then one note-off → **exactly one** voice remains active.
  - A second note-off for that pitch → no voices remain active.
  - A note-off for a pitch with nothing sounding → no-op, and in particular does not disturb an
    inactive slot that still carries that `midiNote` from an earlier note.
  - Ordinary non-overlapping play still behaves exactly as before.
- [x] **Verify**: null tests bit-identical. Every existing baseline is a single note with no overlap,
  so this change cannot reach them — a diff would mean the fix altered the ordinary path.
- [x] **Verify**: unit suite green.
- [x] Commit.

**Implemented 2026-08-20, as `src/Tests/UnitTests/OvertoneEngineVoiceTests.cpp`.** Three notes for
whoever reads this next:

- **How voice count is observed, which this chapter did not specify.** The engine exposes no voice
  inspection, and adding an accessor purely for a test would widen the public surface for the test's
  convenience. Instead each case renders a **reference engine in lockstep** with the engine under
  test: voices started on the same sample at the same pitch are identical to each other, so N
  sounding voices are exactly N times the reference block, and "neither released" / "one released" /
  "both released" fall out as scale factors of 2 / 1 / 0. No production-code change was needed.
- **The tests were validated by watching them fail.** The old `noteOff()` was temporarily restored,
  rebuilt, and the suite re-run: the stacked case failed with exactly its intended message. That step
  also revealed that **only one of the three cases actually discriminates against this bug** — the
  no-op case and the ordinary-play case both pass against the old implementation too, because
  clearing `isActive` on an already-inactive slot is harmless. They are kept deliberately: they pin
  the *contract* (a note-off for a pitch that is not sounding does nothing) rather than the defect,
  so they catch a different class of future regression. Worth knowing before anyone concludes from a
  green run that all three are guarding the same thing.
- **`allocateNote()`'s doc comment was left alone.** It still says `noteNumber` "is kept because a
  smarter policy would want it", which stayed true: the smarter policy landed in `noteOff()`, and
  `allocateNote()` still ignores the argument by the deliberate choice recorded above.

---

## Chapter 3 — Sine-sign recovery for negative-frequency harmonics

In `retuneHarmonics()`'s already-running branch, the outgoing angle's sine is recovered from its cosine
without a trig call (`OvertoneEngine.cpp:140`):

```cpp
const double sinOld = std::sqrt(std::max(0.0, 1.0 - cosOld * cosOld));
```

That is always non-negative, which is correct only while the angle lies in `(0, π)`. A harmonic driven
to **negative** frequency has a negative angular frequency, so its sine is negative and `sinOld` takes
the wrong sign — making the rebuilt `secondLastSample` wrong for that harmonic on every retune. The
existing comment at `:134-140` already states this precondition precisely and names the flag.

Negative frequencies are reachable only when `ParameterConfigs::frequencyOffsetAliasingEnabled` is
true; it defaults to `false`, under which such a harmonic is zeroed instead.

### Why this is being fixed now rather than documented and deferred

Two reasons, and the second is the load-bearing one.

**It is nearly free.** The sign needs **no new state**. `retuneHarmonics()` already computes exactly
the required value at `:88` for the phase-accumulator advance:

```cpp
const double oldHarmonicFrequency = note.frequency * (h + 1) + note.frequencyOffsetAtLastRetune;
```

For `|f| < Nyquist` the angle `θ = 2πf/sr` lies in `(−π, π)`, so `sign(sin θ) == sign(f)` exactly.

**The path is going to become reachable on purpose.** The developer's stated intent (2026-08-19) is
that this fold-back is **not merely an artifact to be switched off** — it is a **sound-design feature
candidate**, because letting harmonics fold through zero produces *a partially inverted harmonic
sequence generated by the oscillator itself*. It should therefore become part of the **configurable
constants system** so a user can actually reach it. That makes this fix a **prerequisite for shipping
that feature**, not latent-bug hygiene: anyone enabling the flag today inherits a defect whose symptom
mimics the wandering-amplitude bug that `8cbc7dd` is documented as having *solved*, which is actively
misleading.

**Scope boundary:** exposing the flag is **not** in this plan. The configurable-constants system is
**P4 on the infrastructure priority stack and is not built yet** (`plugin-vision.md:85`), so exposure
is blocked on a system that does not exist. This plan fixes the maths and gives the path its first
regression coverage, so that when P4 lands the behaviour underneath is already proven.

### Steps

- [x] Recompute the outgoing harmonic frequency inside the `newActiveHarmonicCount` loop and apply the
  sign:

  ```cpp
  // The outgoing angle's frequency, rebuilt from the values retuneHarmonics() has not yet
  // overwritten. Its sign is the sine's sign: for |f| < Nyquist the angle is in (-pi, pi), where
  // sin and the angle always agree in sign. Recovering only the magnitude, as this did before,
  // silently negated every negative-frequency harmonic's rebuilt state.
  const double oldHarmonicFrequency = note.frequency * (h + 1) + note.frequencyOffsetAtLastRetune;
  const double sinOld = std::copysign(std::sqrt(std::max(0.0, 1.0 - cosOld * cosOld)),
                                      oldHarmonicFrequency);
  ```

  **Ordering precondition:** this must be computed while `note.frequency` and
  `note.frequencyOffsetAtLastRetune` still hold the *outgoing* values. The function's own contract
  (`OvertoneEngine.h:201-205`) already requires that of its caller and overwrites them on the way out,
  so confirm during implementation that the overwrite happens after this loop.

- [x] Update the `:134-140` comment: it currently explains why taking the positive root is *acceptable*
  given a precondition. After the fix it should explain why `copysign` is *correct*, and keep the
  existing note that `max()` is only floating-point-drift protection and no part of the sign reasoning.
- [x] Record the `|f| < Nyquist` precondition explicitly. It holds today because
  `ParameterConfigs::frequencyOffsetMin` is `-10000`, so a harmonic cannot fall below −10 kHz and
  cannot wrap past −π at any real sample rate. **`computeActiveHarmonicCount()` does not enforce
  this** — it tests only `< sampleRate / 2.0`, which any negative number passes.

- [x] Add a null-test case with the aliasing path exercised, giving it its **first-ever** regression
  coverage. **Obstacle to solve first:** `frequencyOffsetAliasingEnabled` is a compile-time
  `inline bool` in `ParameterConfigs.h:230`, not a runtime setting, so `tests/audio/overtone_tests.json`
  cannot currently select it the way it selects oversampling via `tests/settings/*.json`. Options, to be
  decided during implementation:
  - render the fixture from a build with the flag flipped, and mark the case as requiring it (fragile,
    but zero production-code change);
  - move the flag behind the same settings mechanism the oversampling factor already uses (cleaner, and
    a step toward P4 — but it is production-code change beyond this chapter's remit).

  The fixture also needs a preset whose `frequencyOffset` is negative enough to drive low harmonics
  through zero — `tests/presets/tuned_overtone.xml` already exercises `frequencyOffset`, so it is the
  natural starting point.
- [x] **Verify**: the three existing baselines stay **bit-identical**. They all run with the flag false,
  where the fix is unreachable — so any movement means the change leaked into the default path.
- [x] **Verify**: the new aliasing baseline is stable across two consecutive runs before it is approved.
- [x] **Verify**: unit suite green.
- [x] Commit.

**Implemented 2026-08-20.** Four notes, one of which corrects an assumption this chapter made:

- **The obstacle in step 4 was resolved by ruling (2026-08-20): hand-flip the flag, do not wire it to
  a setting.** Both of this chapter's listed options were rejected, and so was a third found during
  implementation (letting `NullTestRunner` write the mutable `inline bool` from a test-case field).
  The reason is that the flag's destination is already decided — **`Constants.h`, as part of the
  configurable-constants system (P4)** — so routing it through `UserSettingsManager` would put it in
  the wrong home and have to be undone. The cost is accepted knowingly: until P4, the aliasing case
  only passes in a hand-edited build.
- **The fixture therefore lives in its own file**, `tests/audio/overtone_aliasing_tests.json`, not in
  `overtone_tests.json`. With the flag at its shipped `false` it fails (RMS diff 0.552910), so
  putting it in the default suite would have left every future step's verification permanently red.
  The file carries `_requires` and `_covers` keys stating this; the runner ignores unknown keys.
- **This chapter assumed a null test could cover the fix, and a first reading during implementation
  said it could not — the reading was wrong, and only the experiment settled it.** The argument was
  that a static-parameter render performs just one already-running retune, at the *same* angle, where
  `secondLast = x·cosOld − ((x·cosOld − secondLast)/sinOld)·sinOld` is an identity and `sinOld`'s
  sign cancels. It does not cancel, because `sinNew` comes from a correctly-signed `std::sin` while
  `sinOld` came from a bare `sqrt`: the rebuilt sample becomes `sin(p + a)` instead of `sin(p − a)`.
  Reverting the `copysign` and re-rendering fails the case at **RMS diff 1.105820**. Worth keeping
  because the lesson generalises: when reasoning says a test cannot detect a bug, run it before
  writing the limitation down.
  - Also non-obvious, and needed for any future case like this: a static render *does* reach the
    already-running branch at all, because `lastSeenTuningValues` starts zero-initialised, so the
    first dirty-check always fires and retunes the voice that was started microseconds earlier in
    the same sample.
- **The Nyquist precondition went into `computeActiveHarmonicCount()`'s contract, not only the body
  comment.** "This function bounds `f` above but not below" survives any reimplementation, so it is
  caller-facing contract; the header now says the lower bound comes from
  `ParameterConfigs::frequencyOffsetMin` instead of from anything in the engine.

---

## Known issues / follow-ups (for whatever plan comes next)

- **`OvertoneEngine::registry` is now a dead member.** Chapter 1 removed the last use of it:
  `noteOn()`'s `getParameterValue()` calls were the only reads outside the constructor, and the
  constructor's body binds to its *parameter*, not the member (both are named `registry`, so the
  parameter shadows it). The reference is therefore stored and never read. Not removed here — deleting
  a member is beyond a chapter scoped to "two pointer arrays", and nothing warns about an unused
  private reference member, so it is invisible rather than noisy. Note the class contract's "the
  registry must outlive this object" stays true either way: the cached atomics point into the APVTS
  the registry owns. Found during implementation, 2026-08-19.

- **`sinOld` can be exactly zero, and it is used as a divisor.** `:151` computes
  `y = (x * cosOld - note.secondLastSample[h]) / sinOld`. When the outgoing angle is `0` or `π`,
  `cosOld` is `±1` and `sinOld` is `0`, giving a division by zero and a NaN that would propagate into
  the voice's state. Reachable at `f == 0` exactly, which the aliasing path can produce when the offset
  precisely cancels a harmonic's frequency. **Pre-existing and untouched by Chapter 3** — the
  `copysign` fix changes the sign, not the zero case. Found by reading during the 2026-08-19 grill; not
  reproduced. Worth resolving alongside whatever makes the aliasing path user-reachable, since that is
  when it stops being unreachable-by-default.
- **`plugin-vision.md:777` points at a closed plan.** It says P4 "is the subject of Chapter 4 of the
  active codebase-cleanup plan", but that plan closed on 2026-08-09. Doc drift, noted during the grill.
- **Exposing `frequencyOffsetAliasingEnabled` to users** is a feature candidate for when P4 lands —
  see Chapter 3's reasoning for the sound-design rationale. Not this plan's work, recorded so the
  intent is not lost. **Its destination is now decided (2026-08-20): `Constants.h`, as part of the
  configurable-constants system**, not `UserSettingsManager` and not a test-case field.

- **`tests/audio/overtone_aliasing_tests.json` cannot run unattended, and that is the cost of the
  ruling above.** It only passes in a build with the flag hand-edited to `true`. Whoever implements
  P4 should fold it back into the default suite — at which point its baseline must be re-approved,
  since the fixture is currently a flag-true render sitting in a flag-false repository. Until then,
  the `_requires` note in the file is the only thing stopping a future session from reading its
  failure as a regression.

- **`retuneHarmonics()`'s sign recovery depends on `ParameterConfigs::frequencyOffsetMin` and nothing
  enforces the link.** `sign(sin θ) == sign(f)` needs `|f| < Nyquist`; the lower bound comes only
  from that parameter's `-10000` floor. Widening the range breaks the sign recovery silently — no
  compiler error, no test failure at the default flag setting. Written into
  `computeActiveHarmonicCount()`'s contract, but a contract is not enforcement.
