# Overtone Engine Pitch-Modulation — Implementation Plan

## Context

`docs/plans/2026-07-08_overtone-engine-performance-and-pitch-modulation.md` is the research/design
doc this plan executes. That doc is a deliberately prose-only reference (its own explicit format
choice) and its own Status section already reads as settled/closed — no further sessions were
scheduled against it. This is therefore a **new, separate, checkbox-driven plan**, not a continuation
of it. Read the research doc's Chapters 1, 3, and 4 for the *why* behind the decisions below; this
plan only restates what's needed to execute.

This plan closes `TODO.txt` line 17 ("attach tuningComponent parameters to the actual overtoneEngine")
and, per the developer's explicit direction during scoping, goes further than the research doc's own
minimal recommendation (snapshot-at-note-on only, then a canary test): the developer rejected
snapshot-only and block-rate-only as unacceptable for pitch-bend/vibrato use cases, so this plan wires
**live retuning of already-sounding notes** from the start, via a small runtime-selectable switch
(`ParameterConfigs::pitchUpdateStrategy`) rather than the research doc's heavier
Manager/singleton-based `ParameterUpdateStrategyManager` — the developer judged that registry
over-engineered for what will likely only ever be a handful of strategies, and asked instead to unify
the switch directly into `ParameterConfigs.h`, matching its existing flat-inline-constant style.

## Status

Chapters 0–4 done and committed. Chapter 0: `activeNotes` is now a fixed-size pool (`assign()`'d once
in `prepareToPlay()`), `allocateNote()` reuses free slots or steals the oldest-triggered active note,
and `clear()` resets in place instead of emptying the vector. Chapter 1:
`ParameterRegistry::getRawParameterPointer()` added, and `OvertoneEngine` now caches the 5 tuning
parameters' atomic pointers in its constructor (`TuningParameterPointers tuningParams`). Chapters 2–4
(implemented and committed together, per the plan's own note that they're one functional unit):
`computeTunedFrequency()` implements the pitch-combination formula reading the cached pointers;
`noteOn()` now reads volume/phase unconditionally for all harmonics and delegates frequency-dependent
state to the new shared `retuneHarmonics()` helper; `computeActiveHarmonicCount()`/`activeHarmonicCount`
replace the per-sample Nyquist recompute in `readSample()`. Verified via
`python scripts/run_null_tests.py tests/audio/overtone_tests.json --details` — both baselines still
render bit-identical (RMS diff 0.000000), confirming `computeTunedFrequency()` correctly reduces to
plain `getMidiNoteInHertz()` at default tuning.

**Chapters 5–6 are done and committed together as one unit (`8cbc7dd`).** Chapter 5 wired
`PitchUpdateStrategy` (`SampleAccurate`/`Periodic`) live retuning. Chapter 6 went through three rounds of
manual testing, each surfacing real bugs that got root-caused and fixed in turn: §6.1 (amplitude/phase-
recovery patch in `retuneHarmonics()`, replacing the unsound "coefficient-swap-only" assumption), §6.2
(`frequencyOffset` moved to per-harmonic instead of per-note), §6.3 (octave drag-sensitivity constant
corrected, tuned by feel to `0.005f`), §6.4 (`frequencyOffset` aliasing around 0 Hz made an explicit
opt-in via `frequencyOffsetAliasingEnabled`, defaulting to `false`), and §6.6 (exact live phase-
accumulator for harmonic reactivation, tracked for all 512 harmonics regardless of activity). §6.5's
original approximate reactivation fix shipped, was tested against a real pitch-bend sweep, and was found
insufficient — kept in the plan as a record of what didn't work and why; §6.6 replaced it. A further bug
(frequencyOffset causing large peak-level swings, up to +13dB observed) was investigated empirically
(static-offset renders showed RMS flat across every case, peak varying non-monotonically) and classified
as intentional/inherent behavior — logged in Known Issues for the planned output normalizer to handle,
not fixed here. All manual verification is confirmed by the developer.

**Chapter 7 is done and committed (`c910561`).** Added `tests/presets/tuned_overtone.xml` (octave=+1,
semitone=+7, cent=+50, coarsePitch=+3.5, frequencyOffset=+100) and a matching `overtone_tests.json`
entry/baseline. Sanity-checked via FFT before approving: dominant peak at 1087.43Hz matches the
hand-computed harmonic-0 frequency (987.77Hz fundamental from `computeTunedFrequency()` + 100Hz
`frequencyOffset` applied per-harmonic) to within one FFT bin; a second peak cluster at ≈2077Hz matches
harmonic 1. Confirms the offset isn't silently collapsing back to a plain harmonic series.

**Plan complete — every checkbox across Chapters 0–7 and the Documentation updates section is checked.**
`docs/conventions.md`, `docs/glossary.md` (5 new terms), and `docs/lessons.md` (5 entries, expanded from
the originally-planned 2 once the full extent of Chapter 6's debugging was known) are updated;
`TODO.txt` line 17 is deleted. This plan is ready for the developer's own manual review/archival per
`CLAUDE.md`'s plan-lifecycle rules (never auto-moved to `docs_old/plans/`).

## Decisions made during scoping (for context, not re-litigated here)

- **Live retuning, not snapshot-at-note-on.** Rejected explicitly: it would make the plugin unusable
  for pitch-bends/vibrato/anything that needs to hear a change while a note is held.
- **Two strategies built now: `SampleAccurate` and `Periodic`.** `Staggered` (round-robin, one
  harmonic per sample) is designed on paper in the research doc §3.3 but deferred — see Known Issues.
- **No `ParameterUpdateStrategyManager` class.** A plain `enum class PitchUpdateStrategy` plus a
  couple of inline variables in `ParameterConfigs.h`, switchable at runtime by editing the variable
  (no UI yet — this is a dev-facing switch for now, same spirit as editing any other `Constants.h`/
  `ParameterConfigs.h` value today).
- **`Periodic`'s cadence is a fixed sample count, independent of host buffer size** (developer deferred
  this specific call) — predictable across hosts/sessions; the retune cursor persists across
  `processBlock()` calls rather than resetting at block boundaries.
- **Voice stealing (Chapter 0): oldest-active-note-steal**, with no user-facing choice built now — the
  developer asked for this to be structured so a future strategy swap is localized, not to actually
  build the switch yet.

---

## Files to be touched

- `src/Generators/OvertoneGenerator/OvertoneEngine.h` / `.cpp` — the whole implementation lives here:
  bounded voice pool, cached parameter pointers, the tuning formula, `activeHarmonicCount` hygiene,
  `retuneHarmonics()`, and the live-retune wiring in `processBlock()`.
- `src/Graphics/Configs/ConfigFactory.cpp` — Chapter 6 only: fix the octave drag-sensitivity constant.
- `src/Core/Parameters/ParameterRegistry.h` / `.cpp` — add `getRawParameterPointer()`.
- `src/Core/Parameters/ParameterConfigs.h` — add `PitchUpdateStrategy` enum and its two inline
  switches.
- `tests/audio/overtone_tests.json` — new test case(s) exercising non-default tuning parameters.
- `tests/presets/` — new preset fixture(s) backing those test cases.
- `docs/conventions.md` — document the flat-inline-switch pattern this plan uses (as an intentional
  *alternative* to the Manager/Factory singleton pattern for small, closed, dev-facing option sets).
- `docs/glossary.md` — add `activeHarmonicCount`, `PitchUpdateStrategy`, and the read-cost/apply-cost
  distinction (carried over from the research doc, which defined but never recorded them).
- `docs/lessons.md` — two non-obvious discoveries surfaced while designing this plan (see Chapters 2
  and 4 below) are worth capturing once implemented.
- `TODO.txt` — remove line 17 once this plan is complete.

---

## Chapter 0 — Bounded voice pool (prerequisite bug fix)

This is a real, already-existing bug independent of pitch modulation (research doc Chapter 0):
`activeNotes` is an unbounded `std::vector` that grows by one `ActiveNote` (~16.4KB) on every
note-on *ever played in the plugin's lifetime*, and `noteOff()` never erases anything. This
reallocates on the audio thread and makes `readSample()`'s cost grow with total-notes-ever-played,
not concurrent voices. Every cost estimate this plan makes below (for retuning 32 voices × 512
harmonics) assumes a bounded pool — so this must land first.

- [x] In `OvertoneEngine.h`, add to `ActiveNote`:
  ```cpp
  int activeHarmonicCount = 0;         // see Chapter 3
  std::uint64_t noteOnSequence = 0;    // see below — used to find "oldest" for voice-stealing
  ```
- [x] Add an engine-level counter: `std::uint64_t nextNoteOnSequence = 0;`
- [x] Change `prepareToPlay()` to size the pool exactly once and never again:
  ```cpp
  void OvertoneEngine::prepareToPlay(double newSampleRate, int /*samplesPerBlock*/, int maxNotes)
  {
      sampleRate = newSampleRate;
      activeNotes.assign(maxNotes, ActiveNote{});
  }
  ```
  This replaces the current `activeNotes.reserve(maxNotes)` (which only pre-allocates capacity but
  still lets the vector *grow* past it via `push_back`). `assign()` fixes the size permanently — no
  `push_back`/`erase` on `activeNotes` anywhere from this point on.
- [x] Add a private `ActiveNote& allocateNote(int noteNumber)`:
  ```cpp
  OvertoneEngine::ActiveNote& OvertoneEngine::allocateNote(int noteNumber)
  {
      juce::ignoreUnused(noteNumber);

      for (auto& note : activeNotes)
          if (!note.isActive)
              return note;

      // All voices in use: steal the oldest-triggered one.
      auto oldest = std::min_element(activeNotes.begin(), activeNotes.end(),
          [](const ActiveNote& a, const ActiveNote& b) { return a.noteOnSequence < b.noteOnSequence; });
      return *oldest;
  }
  ```
- [x] Rewrite `noteOn()` to reset the allocated slot before reuse (`note = ActiveNote{};` — cheap
  fixed-size array reset, not a heap allocation, fine on the audio thread) and stamp
  `note.noteOnSequence = nextNoteOnSequence++;`. The rest of `noteOn()`'s body is replaced in
  Chapter 2/4 below — don't reimplement the harmonic-init loop here, just get the pool mechanics
  right first.
- [x] `noteOff()` is unchanged (still a linear scan flipping `isActive = false` for matching
  `midiNote`) — reuse happens lazily, on the *next* `noteOn()` that needs a slot.
- [x] **Verify**: with this alone (harmonic-init loop still using today's logic), confirm via
  `python scripts/run_null_tests.py tests/audio/overtone_tests.json --details` that existing
  baselines (`C4_2sec.wav`, `A4_1sec_8x.wav`) still render identically — this change is pool
  mechanics only, no audible behavior should differ yet.
- [x] Commit: "Bound OvertoneEngine's voice pool to a fixed size with oldest-note stealing".

**Implementation note (not its own checkbox, but a direct consequence of the "no push_back/erase on
`activeNotes`" invariant above):** `clear()` also had to change — `activeNotes.clear()` would have
shrunk the now-fixed-size pool to zero. It now resets every slot in place (`note = ActiveNote{};`)
instead, preserving pool size.

---

## Chapter 1 — Cached parameter-pointer reads

Today, every parameter read goes through `ParameterRegistry::getParameterValue()`, which calls
`apvts.getRawParameterValue(name)` — a string-keyed lookup — every single time. That's fine at
note-on (rare), but this plan is about to read the 5 tuning parameters every sample or every N
samples, so the string lookup needs to happen once, not per-read (research doc §1.1).

- [x] In `ParameterRegistry.h`/`.cpp`, add:
  ```cpp
  std::atomic<float>* getRawParameterPointer(const juce::String& parameterName) const;
  ```
  implemented as `return apvts.getRawParameterValue(parameterName);` — same underlying JUCE call as
  today, just exposing the pointer instead of immediately dereferencing it, so a caller can cache it.
- [x] In `OvertoneEngine.h`, add:
  ```cpp
  struct TuningParameterPointers
  {
      std::atomic<float>* octave = nullptr;
      std::atomic<float>* semitone = nullptr;
      std::atomic<float>* cent = nullptr;
      std::atomic<float>* coarsePitch = nullptr;
      std::atomic<float>* frequencyOffset = nullptr;
  };
  TuningParameterPointers tuningParams;
  ```
- [x] Resolve all 5 pointers once in `OvertoneEngine`'s constructor (safe: `PluginProcessor`'s member
  order constructs `registry` before `overtoneEngine`, so the APVTS layout already exists):
  ```cpp
  OvertoneEngine::OvertoneEngine(ParameterRegistry& registryRef)
      : registry(registryRef)
  {
      tuningParams.octave          = registry.getRawParameterPointer(ParameterConfigs::octaveID);
      tuningParams.semitone        = registry.getRawParameterPointer(ParameterConfigs::semitoneID);
      tuningParams.cent            = registry.getRawParameterPointer(ParameterConfigs::centID);
      tuningParams.coarsePitch     = registry.getRawParameterPointer(ParameterConfigs::coarsePitchID);
      tuningParams.frequencyOffset = registry.getRawParameterPointer(ParameterConfigs::frequencyOffsetID);
  }
  ```
- [x] **Verify**: compiles; no behavior change yet (nothing reads through these pointers until
  Chapter 2). No test run needed for this step alone.
- [x] Commit: "Cache atomic pointers for the 5 tuning parameters instead of per-read string lookup".

---

## Chapter 2 — Pitch-combination formula & correctness at note-on

This wires the actual formula (research doc §3.1, already confirmed there) and fixes a real bug this
plan's own retuning work would otherwise expose: **harmonic volume/phase are currently only read for
harmonics below Nyquist *at note-on***, gated by the same `if` that computes the recurrence
coefficient. Once retuning can bring a previously-inactive harmonic into range mid-note (Chapter 4),
that harmonic's `volumes[h]`/`phases[h]` would still be sitting at their zero-initialized defaults —
silently mute, regardless of what the user set on the harmonic editor. Decoupling "read the cheap
per-harmonic UI values" from "compute the expensive recurrence state" fixes this pre-emptively.

- [x] Add a small rounding helper (int-typed APVTS params come back as float from
  `getRawParameterValue`, exact but worth rounding defensively):
  ```cpp
  static int roundToInt(float value) { return static_cast<int>(std::lround(value)); }
  ```
- [x] Add `double OvertoneEngine::computeTunedFrequency(int midiNote) const`, reading the cached
  pointers directly (matches research doc §3.1's formula exactly):
  ```cpp
  double OvertoneEngine::computeTunedFrequency(int midiNote) const
  {
      const double baseFrequency = juce::MidiMessage::getMidiNoteInHertz(midiNote);

      const int   octave          = roundToInt(tuningParams.octave->load());
      const int   semitone        = roundToInt(tuningParams.semitone->load());
      const int   cent            = roundToInt(tuningParams.cent->load());
      const float coarsePitch     = tuningParams.coarsePitch->load();
      const int   frequencyOffset = roundToInt(tuningParams.frequencyOffset->load());

      const double totalSemitones = (octave * 12) + semitone + (cent / 100.0) + coarsePitch;
      const double frequencyRatio = std::pow(2.0, totalSemitones / 12.0);

      return (baseFrequency * frequencyRatio) + frequencyOffset;
  }
  ```
- [x] Rewrite `noteOn()`'s body (continuing from Chapter 0's pool allocation) to read volume/phase
  unconditionally for all 512 harmonics, then delegate frequency-dependent state entirely to
  `retuneHarmonics()` (built next in Chapter 4 — this step can stub it as a direct port of today's
  loop if implemented before Chapter 4, but the two are small enough to do together):
  ```cpp
  void OvertoneEngine::noteOn(int noteNumber, float velocity)
  {
      juce::ignoreUnused(velocity);

      ActiveNote& note = allocateNote(noteNumber);
      note = ActiveNote{};
      note.midiNote = noteNumber;
      note.isActive = true;
      note.noteOnSequence = nextNoteOnSequence++;

      for (int h = 0; h < Constants::harmonicAmount; ++h)
      {
          note.volumes[h] = registry.getParameterValue(ParameterConfigs::harmonicVolumeID(h));
          note.phases[h]  = registry.getParameterValue(ParameterConfigs::harmonicPhaseID(h));
      }

      retuneHarmonics(note, computeTunedFrequency(noteNumber));
  }
  ```
- [x] **Verify**: this step depends on Chapter 4's `retuneHarmonics()` existing, so verification
  happens together with Chapter 4's checkpoint — don't run tests on this step in isolation.
- [x] Commit alongside Chapter 4 (same functional unit — see Chapter 4's own commit checkbox).

---

## Chapter 3 — `activeHarmonicCount` hygiene

`readSample()` currently recomputes `harmonicFrequency = note.frequency * (h+1)` and re-checks the
Nyquist bound on *every sample, for every harmonic* — even though this only actually changes when the
note's frequency changes. This is free to fix now, has zero design risk, and removes the only
per-sample branch in the hot loop (research doc §1.3/Chapter 4 — also what makes the loop SIMD-ready
later, though SIMD itself is out of scope here).

- [x] Add a private helper:
  ```cpp
  int OvertoneEngine::computeActiveHarmonicCount(double frequency) const
  {
      int count = 0;
      for (int h = 0; h < Constants::harmonicAmount; ++h)
      {
          if (frequency * (h + 1) < sampleRate / 2.0)
              count = h + 1;
          else
              break; // harmonicFrequency is monotonic in h -- safe to stop here
      }
      return count;
  }
  ```
- [x] Simplify `readSample()` to bound itself on `note.activeHarmonicCount` with no per-sample
  recompute:
  ```cpp
  double OvertoneEngine::readSample()
  {
      double output = 0.0;

      for (auto& note : activeNotes)
      {
          if (!note.isActive)
              continue;

          double noteOut = 0.0;

          for (int h = 0; h < note.activeHarmonicCount; ++h)
          {
              const double y = note.recurrenceCoefficients[h] * note.lastSample[h] - note.secondLastSample[h];
              note.secondLastSample[h] = note.lastSample[h];
              note.lastSample[h] = y;
              noteOut += y * note.volumes[h];
          }

          output += noteOut;
      }

      return output;
  }
  ```
- [x] `activeHarmonicCount` itself is only ever written by `retuneHarmonics()` (Chapter 4) — nothing
  to wire here yet beyond the helper and the simplified read loop.
- [x] **Verify**: together with Chapter 4 (see that chapter's checkpoint) — `activeHarmonicCount`
  isn't populated by anything until `retuneHarmonics()` exists.

---

## Chapter 4 — `retuneHarmonics()`: the shared retune/init helper

This is the one function every path (note-on, sample-accurate retune, periodic retune) funnels
through, so the logic for "what happens when the set of below-Nyquist harmonics changes" is written
exactly once (research doc §3.4's original point, even without the full registry).

**The one non-obvious correctness rule this function encodes**: swapping a coefficient for an
*already-active* harmonic is safe and click-free (the recurrence continues from wherever
`lastSample`/`secondLastSample` currently are — research doc §3.2). But a harmonic that is *newly*
brought into range by a downward retune (or a fresh note) has no running recursion yet — feeding it a
new coefficient against stale/zero `lastSample`/`secondLastSample` would either produce silence (if
they're still zero) or a discontinuity (if they're frozen from a previous activation). So any harmonic
crossing from inactive → active must have its phase state *freshly derived* from `phases[h]`, exactly
like today's `noteOn()` does — never just coefficient-swapped.

- [x] Add the shared helper:
  ```cpp
  void OvertoneEngine::retuneHarmonics(ActiveNote& note, double newFrequency)
  {
      const int newActiveHarmonicCount = computeActiveHarmonicCount(newFrequency);
      const int previouslyActiveCount  = note.activeHarmonicCount;

      for (int h = 0; h < newActiveHarmonicCount; ++h)
      {
          const double harmonicFrequency  = newFrequency * (h + 1);
          const double angularFrequency   = juce::MathConstants<double>::twoPi * harmonicFrequency / sampleRate;

          note.recurrenceCoefficients[h] = 2.0 * std::cos(angularFrequency);

          if (h >= previouslyActiveCount)
          {
              // Newly active this retune (or a brand-new note) -- no recursion running yet.
              const double phaseRadians = juce::MathConstants<double>::twoPi * note.phases[h];
              note.lastSample[h]       = std::sin(phaseRadians);
              note.secondLastSample[h] = std::sin(phaseRadians - angularFrequency);
          }
          // else: already running -- coefficient swap only, recursion continues untouched.
      }

      note.frequency          = newFrequency;
      note.activeHarmonicCount = newActiveHarmonicCount;
  }
  ```
  Harmonics that drop *out* of range (frequency moved up) need no cleanup — `readSample()` already
  stops reading past `activeHarmonicCount`, and if that harmonic re-enters range later, the
  `h >= previouslyActiveCount` branch above re-initializes it fresh rather than trusting old state.
- [x] Wire `noteOn()` (Chapter 2) to call this — a brand-new note has `activeHarmonicCount == 0` by
  construction (`ActiveNote{}` default), so every harmonic below Nyquist is correctly treated as
  "newly active," matching today's note-on behavior exactly.
- [x] **Verify**: run `python scripts/run_null_tests.py tests/audio/overtone_tests.json --details`.
  With all 5 tuning parameters at their defaults (0/0/0/0.0/0), `computeTunedFrequency()` reduces to
  exactly `juce::MidiMessage::getMidiNoteInHertz(midiNote)` — the existing baselines should render
  bit-identical. If they don't, stop and diagnose before continuing; this is the regression check for
  everything above.
- [x] Commit: "Wire the 5 tuning parameters into note-on frequency via a shared retune helper" (covers
  Chapters 2–4 together — they're one functional unit and don't split cleanly).

---

## Chapter 5 — Live retuning: `PitchUpdateStrategy`

This is the actual "already-held notes respond to knob movement" behavior the developer asked for.
Two strategies, switched by a plain inline variable (no Manager/registry class — see this plan's
Context section for why):

- [x] In `ParameterConfigs.h`, add:
  ```cpp
  enum class PitchUpdateStrategy { SampleAccurate, Periodic };

  inline PitchUpdateStrategy pitchUpdateStrategy = PitchUpdateStrategy::SampleAccurate;
  inline int pitchRetunePeriodSamples = 64; // Periodic only; independent of host buffer size
  ```
- [x] In `OvertoneEngine.h`, add engine-level state for change-detection and the periodic cursor:
  ```cpp
  std::array<float, 5> lastSeenTuningValues { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
  int samplesSinceLastPeriodicRetune = 0;
  ```
- [x] Add a dirty-check helper — reading the 5 parameters is free (cached pointers), but the *apply*
  side (`retuneHarmonics()`'s `cos()` calls) is what this guards, so it's worth skipping entirely when
  nothing actually changed since the last check:
  ```cpp
  bool OvertoneEngine::tuningParametersChanged()
  {
      const std::array<float, 5> current {
          tuningParams.octave->load(), tuningParams.semitone->load(), tuningParams.cent->load(),
          tuningParams.coarsePitch->load(), tuningParams.frequencyOffset->load()
      };

      if (current == lastSeenTuningValues)
          return false;

      lastSeenTuningValues = current;
      return true;
  }
  ```
- [x] Add the retune-all-notes pass:
  ```cpp
  void OvertoneEngine::retuneAllActiveNotes()
  {
      for (auto& note : activeNotes)
          if (note.isActive)
              retuneHarmonics(note, computeTunedFrequency(note.midiNote));
  }
  ```
- [x] Wire the strategy dispatch into `processBlock()`'s existing per-sample loop, right before
  `readSample()`:
  ```cpp
  for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
  {
      // ... existing MIDI handling unchanged ...

      switch (ParameterConfigs::pitchUpdateStrategy)
      {
          case ParameterConfigs::PitchUpdateStrategy::SampleAccurate:
              if (tuningParametersChanged())
                  retuneAllActiveNotes();
              break;

          case ParameterConfigs::PitchUpdateStrategy::Periodic:
              if (++samplesSinceLastPeriodicRetune >= ParameterConfigs::pitchRetunePeriodSamples)
              {
                  samplesSinceLastPeriodicRetune = 0;
                  if (tuningParametersChanged())
                      retuneAllActiveNotes();
              }
              break;
      }

      const float output = static_cast<float>(readSample());
      // ... existing output-buffer write unchanged ...
  }
  ```
- [x] **Verify — functional**: with `pitchUpdateStrategy = SampleAccurate`, hold a note (standalone
  build or host) and move `coarsePitch`/`octave` live; confirm pitch changes audibly with no click.
  Repeat with `Periodic` and confirm the same, with a very slightly coarser response (bounded by
  `pitchRetunePeriodSamples`). Confirmed by the developer across the full multi-round testing pass
  (see Chapter 6's rounds of testing) — both strategies verified, not just `SampleAccurate`.
- [x] **Verify — regression**: re-run `python scripts/run_null_tests.py tests/audio/overtone_tests.json
  --details` — with tuning left at defaults for the whole render, no retunes should ever actually fire
  (`tuningParametersChanged()` returns false every check), so output should still match baseline
  exactly regardless of which strategy is active. Re-confirmed after every Chapter 6 fix landed.
- [x] Commit: combined with Chapter 6's commit into one — see that chapter's commit checkbox.

---

## Chapter 6 — Correctness fixes surfaced during Chapter 5 manual testing

Manual testing of Chapter 5's live retuning (holding a note, dragging tuning knobs) surfaced five
confirmed bugs across two rounds of testing, each root-caused against the actual source before any fix
was written — not guessed at from symptoms alone. Four are DSP correctness bugs in the pitch-modulation
math this plan itself introduced (§6.1, §6.2, §6.4, §6.5); one is an adjacent UI bug the developer asked
to fold into this same pass rather than track separately (§6.3). This chapter must land **before**
Chapter 7, because Chapter 7 exists to author correctness baselines for non-default tuning — approving a
baseline against still-buggy output would bake the bug in as "correct" permanently, exactly the trap
Chapter 7's own review step already guards against for the tuning-formula bug alone.

A fourth report — "`SampleAccurate` still sounds like it's retuning in batches" — was investigated and
is **not** a bug: an agent traced the full parameter-update path (`TextLabelDraggableComponent::
mouseDrag()` → `setValueNotifyingHost()` → APVTS atomic → `OvertoneEngine`'s per-sample dirty-check) and
found no batching, throttling, or smoothing anywhere in it. `octave`, `semitone`, `cent`, and
`frequencyOffset` are all `juce::AudioParameterInt` — stepped by design — so dragging any of those will
always sound quantized regardless of retune cadence. Only `coarsePitch` is continuous
(`AudioParameterFloat`, 0.01 steps) and is the correct field to judge "does `SampleAccurate` actually
retune every sample" by ear. (consider making coarsePitch step size a parameterConfig entry, actually we might need to do a round of finding other parameter properties and putting them in there.)

A fifth report — "a harmonic that crosses back below Nyquist doesn't come back" — was traced through
`retuneHarmonics()`'s reactivation branch (`h >= previouslyActiveCount`) and the logic looks correct on
paper: a returning harmonic is always freshly re-derived from `note.phases[h]`, never a stale
coefficient-swap. The leading theory was that this was actually the amplitude-drift bug (§6.1) making a
just-returned harmonic sound masked/inaudible next to other harmonics whose amplitude had drifted
upward — not an independent bug. **Confirmed** on the spectrum analyzer: the harmonic does show up when
it returns, but it does suffer the same volume-change symptom as everything else in §6.1 — this was the
same bug, not a second one. No separate investigation needed; §6.1's fix covers it.

A sixth and seventh bug turned up during a second round of manual testing, after §6.1–§6.3 were already
implemented and verified: `frequencyOffset` aliasing around 0 Hz (§6.4), and incorrect phase restoration
whenever a harmonic is deactivated and later reactivated (§6.5, and it turns out §6.4's silencing is
itself another case that needs the same reactivation-phase fix).

A third round of testing (a 3-bar MIDI clip: static note, then a wide `coarsePitch` sweep, then static
again) showed §6.5's approximation wasn't just theoretically risky — it audibly breaks under completely
ordinary pitch-bend use. §6.1's exact recurrence-recovery keeps continuously-active harmonics'
phase relationships correct throughout a sweep, but any harmonic that got pushed past Nyquist and back
during the sweep (which a wide `coarsePitch` swing does to many harmonics) got re-phased via §6.5's
elapsed-time-since-note-on approximation on return — a value uncorrelated with the actual frequency path
that harmonic took while dormant. The result: harmonics that never left range line up correctly with
each other, harmonics that left and returned land at effectively arbitrary phases relative to the rest —
audible as a sawtooth turning "noisy"/dispersed, worse with a wider sweep since more harmonics cross the
boundary. This is the case §6.5's own caveat flagged as the reason to test the approximation before
committing to it — confirmed, not just a theoretical worry. §6.6 replaces it with the exact
always-live-phase-tracking alternative that was deferred at the time.

### 6.1 — Amplitude drift under retuning

**Root cause.** `retuneHarmonics()`'s "already active: coefficient swap only" branch (as written in
Chapter 4) assumed swapping `recurrenceCoefficients[h] = 2cos(θ)` while leaving `lastSample`/
`secondLastSample` untouched is amplitude-neutral. It isn't. Concretely: an exact two-pole recurrence
`y[n] = 2cos(θ)·y[n-1] - y[n-2]` generates `y[n] = A·sin(θn + φ)` for whatever `(A, φ)` the *current*
`(θ, y[n-1], y[n-2])` triple encodes. Swapping only `θ` and continuing the recurrence with the same two
raw samples does not preserve `A` — working through the angle-sum algebra, the continuation only matches
`A·sin(θ_new·n + φ)` when `θ_new == θ_old`. Every actual retune (i.e. every one where θ changes at all)
introduces some amplitude error; in `SampleAccurate` mode with continuous modulation, this compounds
every sample, which is exactly what "harmonic volumes change during retuning" and "note gets louder the
longer it's held" were.

**Fix — phase/amplitude-recovery patch** (the option chosen over a structural quadrature-oscillator
rewrite; see the recovery/rebuild step below for how it composes with the existing hot loop). Instead of
touching `readSample()`'s per-sample cost at all, `retuneHarmonics()` now *recovers* the harmonic's true
current amplitude and phase from its existing two state samples and the outgoing angle, then rebuilds
`secondLastSample` for the new angle. `lastSample` (i.e. `y[n]`) is never rewritten, so the transition is
still click-free; unlike the old branch, amplitude is now exactly preserved (not forced to any particular
value) because it's recovered from the real current state rather than assumed:

Since every active harmonic's angle is always in `(0, π)` (guaranteed by the strict Nyquist check in
`computeActiveHarmonicCount`), `sin(θ) > 0` always holds — so the outgoing angle's cosine (still sitting
in `recurrenceCoefficients[h]` from the *previous* retune, before this call overwrites it) is enough to
recover its sine via `sqrt(1 - cos²)`, no extra trig call needed, no quadrant ambiguity to resolve:

```cpp
void OvertoneEngine::retuneHarmonics(ActiveNote& note, double newFundamentalFrequency)
{
    const int newActiveHarmonicCount = computeActiveHarmonicCount(newFundamentalFrequency);
    const int previouslyActiveCount  = note.activeHarmonicCount;

    for (int h = 0; h < newActiveHarmonicCount; ++h)
    {
        const double harmonicFrequency = /* see §6.2 -- now includes the per-harmonic offset */;
        const double angularFrequency  = juce::MathConstants<double>::twoPi * harmonicFrequency / sampleRate;
        const double cosNew = std::cos(angularFrequency);

        if (h >= previouslyActiveCount)
        {
            // Newly active this retune (or a brand-new note) -- no recursion running yet.
            const double phaseRadians = juce::MathConstants<double>::twoPi * note.phases[h];
            note.lastSample[h]       = std::sin(phaseRadians);
            note.secondLastSample[h] = std::sin(phaseRadians - angularFrequency);
        }
        else
        {
            // Already running: recover this harmonic's true current amplitude/phase from its
            // existing state and the OUTGOING angle (still encoded in recurrenceCoefficients[h],
            // not yet overwritten), then rebuild secondLastSample for the new angle. lastSample
            // itself is untouched -- click-free -- and amplitude is recovered exactly, not
            // forced, so it can no longer drift.
            const double cosOld = note.recurrenceCoefficients[h] * 0.5;
            const double sinOld = std::sqrt(std::max(0.0, 1.0 - cosOld * cosOld)); // theta in (0,pi)
            const double sinNew = std::sin(angularFrequency);

            const double x = note.lastSample[h];                              // amplitude * sin(phase)
            const double y = (x * cosOld - note.secondLastSample[h]) / sinOld; // amplitude * cos(phase)

            note.secondLastSample[h] = x * cosNew - y * sinNew;
        }

        note.recurrenceCoefficients[h] = 2.0 * cosNew;
    }

    note.frequency           = newFundamentalFrequency;
    note.activeHarmonicCount = newActiveHarmonicCount;
}
```

This keeps `readSample()`'s per-sample cost completely unchanged (still 1 multiply + 1 subtract per
harmonic) — the added cost (one `sqrt` and one extra `sin` per already-active harmonic) lands entirely in
the "retune apply" cost center, which Appendix D already identified as the dominant cost and already
proposes a Chebyshev-recurrence optimization for. That optimization composes cleanly with this fix: `sin`
obeys the same 3-term angle recurrence `sin((n+1)θ) = 2cos(θ)·sin(nθ) - sin((n-1)θ)` that `cos` does, so
a future pass can seed both sequences from one `cos`/`sin` call per note per retune instead of one per
harmonic — this fix doesn't foreclose that, it just isn't built yet (still out of scope per Appendix D).

- [x] Rewrite `retuneHarmonics()`'s already-active branch per the recovery patch above.
- [x] **Verify**: `python scripts/run_null_tests.py tests/audio/overtone_tests.json --details` — at
  default tuning the dirty-check never fires, so this branch never executes during the existing
  baselines' render; both should still be bit-identical. This confirms the change is inert at rest, not
  that the fix itself is correct — that needs the manual retest below.
- [x] **Verify — manual**: hold a note, sweep `coarsePitch` continuously for several seconds with
  `SampleAccurate` active; confirm the note's overall loudness stays constant instead of climbing, and
  that no individual harmonic's volume audibly wanders relative to the others.

### 6.2 — `frequencyOffset`: per-harmonic, not per-note

**Root cause.** `computeTunedFrequency()` (Chapter 2) folded `frequencyOffset` into the *fundamental*
before `retuneHarmonics()` multiplied by `(h + 1)` — so every harmonic ended up scaled by the same
ratio, staying an exact integer multiple of the (offset-shifted) fundamental. The result stays perfectly
harmonic no matter how large the offset, when the actual intent (an organ/additive-synth-style "detune in
Hz" effect) is for the offset to land each harmonic off its exact overtone position, making the sound
progressively more inharmonic/atonal as the offset grows.

**Fix.** Stop folding `frequencyOffset` into the fundamental. `computeTunedFrequency()` now returns only
the tuned *fundamental* (renamed conceptually, not literally, from "the note's frequency" — its return
value no longer represents the actual played frequency by itself once offset is nonzero):

```cpp
double OvertoneEngine::computeTunedFrequency(int midiNote) const
{
    const double baseFrequency = juce::MidiMessage::getMidiNoteInHertz(midiNote);

    const int   octave      = roundToInt(tuningParams.octave->load());
    const int   semitone    = roundToInt(tuningParams.semitone->load());
    const int   cent        = roundToInt(tuningParams.cent->load());
    const float coarsePitch = tuningParams.coarsePitch->load();

    const double totalSemitones = (octave * 12) + semitone + (cent / 100.0) + coarsePitch;
    const double frequencyRatio = std::pow(2.0, totalSemitones / 12.0);

    return baseFrequency * frequencyRatio;
}
```

`frequencyOffset` is instead read directly from the already-cached pointer wherever a harmonic's actual
frequency is computed, and added *after* the per-harmonic multiply:

```cpp
int OvertoneEngine::computeActiveHarmonicCount(double fundamentalFrequency) const
{
    const int frequencyOffset = roundToInt(tuningParams.frequencyOffset->load());

    int count = 0;
    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        const double harmonicFrequency = fundamentalFrequency * (h + 1) + frequencyOffset;
        if (harmonicFrequency < sampleRate / 2.0)
            count = h + 1;
        else
            break; // still monotonic in h -- a constant additive offset doesn't change that
    }
    return count;
}
```

And in `retuneHarmonics()` (§6.1's snippet above), the `harmonicFrequency` line becomes:

```cpp
const int    frequencyOffset   = roundToInt(tuningParams.frequencyOffset->load());
const double harmonicFrequency = newFundamentalFrequency * (h + 1) + frequencyOffset;
```

(read once per call, outside the loop, same as `computeActiveHarmonicCount` does).

**Known edge case, not solved here:** a large negative `frequencyOffset` combined with a low fundamental
can drive a low-indexed harmonic's frequency negative (e.g. a ~60Hz fundamental with `frequencyOffset =
-10000`). `cos` is even and the recurrence still produces *a* waveform (not silence or NaN), but it
breaks the "prefix" invariant `activeHarmonicCount` is supposed to encode (harmonics 0..count-1 all
valid, contiguous) — a negative-frequency harmonic amid otherwise-valid ones isn't something the current
counting logic detects or excludes. This needs a real design call (clamp to 0? skip and leave a gap
in the SIMD-friendly prefix property? treat as inactive but still contiguous by shifting?) that's
bigger than a bug fix — flagged to Known Issues below rather than guessed at here.

- [x] Remove `+ frequencyOffset` from `computeTunedFrequency()`.
- [x] Add the `frequencyOffset` read + per-harmonic `+ frequencyOffset` to `computeActiveHarmonicCount()`
  and to `retuneHarmonics()`'s `harmonicFrequency` calculation.
- [x] **Verify**: null-test regression (same run as §6.1's checkpoint covers this too — both fixes land
  together). At `frequencyOffset = 0` (the baselines' default), this is a no-op change; bit-identical
  output confirms that.
- [x] **Verify — manual**: hold a note, set `frequencyOffset` to a nonzero value (e.g. +100), and confirm
  by ear/spectrum that the harmonics are no longer exact integer multiples of each other (audibly
  inharmonic/atonal), unlike before this fix.

### 6.3 — Octave `TextLabelDraggableComponent` sensitivity

**Root cause.** `ConfigFactory.cpp:316-318` gives `TuningTextLabelDraggable_Octave` a sensitivity of
`0.00002f`, versus `0.0005f` for every other tuning field (`semitone`/`cent`/`frequencyOffset` via the
shared `TuningTextLabelDraggable` key, and `coarsePitch` via its own key) — 25x *smaller*, despite
octave's range (`-4..4`, 8 steps) being far narrower than any of them. The in-code comment calls this
"finer sensitivity" for octave, which reads as an intentional design choice, but the math goes the wrong
way: a narrower range needs a *larger* sensitivity constant to cover the same on-screen drag distance per
step, not a smaller one. At `0.00002f`, moving one full octave step requires roughly 6,250px of drag —
consistent with the developer's report of needing "almost the whole height of the screen" for one step.

**Fix.** Raise `TuningTextLabelDraggable_Octave`'s sensitivity to roughly match the other fields'
per-step drag distance. Using `cent` (`±100`, sensitivity `0.0005`) as the reference — its per-step drag
distance works out to ~10px/cent — the equivalent constant for octave's 8-unit range starts at `0.0125`
(25x `0.0005`, matching the 25x the range shrinks by), as a starting point to feel-test and adjust — this
is a taste constant, not a derived correctness value. **After live-testing, the developer settled on
`0.005f`** (between the derived starting point and the original buggy `0.00002f`) as what actually felt
right:

```cpp
textLabelDraggableConfigs.emplace(TuningTextLabelDraggable_Octave,
    TextLabelDraggableConfig(TuningTextLabelDraggable_Background, TuningTextLabelDraggable_Outline,
                             TuningTextLabelDraggable_ValueDisplay, FontManager::Main, 0, 0.005f));
```

- [x] Change the octave sensitivity constant in `ConfigFactory.cpp` from `0.00002f` to `0.005f` (tuned by
  feel from the `0.0125f` starting point during manual testing).
- [x] **Verify — manual**: drag the octave field and confirm one octave step now takes a reasonable,
  comparable drag distance to a `cent` step; adjust the constant further to taste if it still feels off.

### 6.4 — `frequencyOffset` aliasing around 0 Hz

**Root cause.** §6.2 made `frequencyOffset` additive per-harmonic (`harmonicFrequency =
fundamentalFrequency * (h + 1) + frequencyOffset`), but didn't guard against the sum going negative. A
low-indexed harmonic on a low fundamental with a large negative `frequencyOffset` can compute a negative
frequency — and `cos()` is an even function, so a negative angle produces the *same* recurrence
coefficient as its positive mirror. The harmonic doesn't go silent; it folds back and plays at
`|harmonicFrequency|` instead — the same "negative frequency aliases to a positive one" phenomenon as
Nyquist folding, just mirrored around 0 Hz instead of around `sampleRate / 2`. This was flagged as a
known-but-unsolved edge case when §6.2 landed; it's now confirmed as an actual behavior worth a real
switch rather than an accident.

**Fix.** The developer wants to *keep* this as a selectable creative option, not eliminate it — so this
is a toggle, not a one-way fix. Add to `ParameterConfigs.h`:

```cpp
inline bool frequencyOffsetAliasingEnabled = false; // true: let harmonics with non-positive frequency
                                                      // fold back and play at their positive mirror instead
```

Default `false` (silence, not fold back) — the developer's explicit call: this project is still in early
development with no released behavior to preserve, so there's no reason to default to the more
surprising/accidental-sounding behavior just to avoid a "change." Aliasing is opt-in. When `true`, a
harmonic whose computed frequency is `<= 0` folds back and plays at `|harmonicFrequency|` (today's
original, unguarded behavior from §6.2). When `false` (default), it's silenced instead — implemented by
zeroing its `lastSample`/`secondLastSample` rather than excluding it from the loop, since `0` is a fixed
point of the recurrence (`2cos(θ)·0 - 0 == 0`): once zeroed, a silenced harmonic costs nothing extra and
needs no per-sample branch in `readSample()` to skip it. See §6.5's combined code for exactly where this
plugs into `retuneHarmonics()` — silencing and reactivation share machinery, since a silenced harmonic
re-entering the audible range needs the exact same phase-restoration treatment as one crossing back
below Nyquist.

- [x] Add `ParameterConfigs::frequencyOffsetAliasingEnabled` (default `false`).
- [x] Wire the silencing branch into `retuneHarmonics()` (combined with §6.5 below — see that section's
  code block for the full picture).
- [x] **Verify — manual**: with `frequencyOffsetAliasingEnabled = false` (default), a very negative
  `frequencyOffset` on a low note should silence the affected harmonic and bring it back cleanly (no
  click, no stale volume) once `frequencyOffset` moves back toward 0. Then set it to `true` and confirm
  that same harmonic instead folds back and plays at its positive mirror frequency, audible as a sudden
  odd interval.

### 6.5 — Phase not restored correctly on harmonic reactivation (superseded by §6.6)

**This section's fix shipped, was tested, and was found insufficient — kept here as the historical
record of what was tried and why it wasn't enough; §6.6 below is what actually landed.** Do not
re-implement this section's code as written; it's superseded.

**Root cause.** Whenever a harmonic re-enters the active/audible range — crossing back below Nyquist
(already possible before this plan), or newly, crossing back above 0 Hz when §6.4's silencing is enabled
— `retuneHarmonics()`'s "newly active" branch resets its phase straight from `note.phases[h]`, the
*note-on* starting phase, as if the note had just begun. It doesn't account for how long the harmonic
has actually been inactive, so reactivation snaps back to the start phase instead of continuing from
where a continuously-playing tone would be — an audible discontinuity every time a harmonic deactivates
and reactivates.

**Fix (approximate, chosen deliberately over the exact alternative — see caveat below).** Track one
cheap per-note counter, `samplesSinceNoteOn`, incremented once per sample for every active note
regardless of which harmonics are active (added in `readSample()`'s existing per-note loop — no new
per-harmonic cost). On reactivation, instead of resetting to the raw configured phase, compute the phase
as if the harmonic had been running continuously **at its current frequency** since note-on:

```cpp
// ActiveNote (OvertoneEngine.h) gains:
std::uint64_t samplesSinceNoteOn = 0;
std::array<bool, Constants::harmonicAmount> harmonicIsAudible{};
```

```cpp
void OvertoneEngine::retuneHarmonics(ActiveNote& note, double newFundamentalFrequency)
{
    const int frequencyOffset        = roundToInt(tuningParams.frequencyOffset->load());
    const int newActiveHarmonicCount = computeActiveHarmonicCount(newFundamentalFrequency);
    const int previouslyActiveCount  = note.activeHarmonicCount;

    for (int h = 0; h < newActiveHarmonicCount; ++h)
    {
        const double harmonicFrequency = newFundamentalFrequency * (h + 1) + frequencyOffset;
        const bool isAudibleNow = ParameterConfigs::frequencyOffsetAliasingEnabled || harmonicFrequency > 0.0;

        const double angularFrequency = juce::MathConstants<double>::twoPi * harmonicFrequency / sampleRate;
        const double cosNew = std::cos(angularFrequency);

        const bool wasActiveLastRetune = (h < previouslyActiveCount) && note.harmonicIsAudible[h];

        if (!isAudibleNow)
        {
            // Silenced (§6.4): zero state so it contributes nothing -- a fixed point of the
            // recurrence, so this costs nothing extra in readSample().
            note.lastSample[h] = 0.0;
            note.secondLastSample[h] = 0.0;
        }
        else if (!wasActiveLastRetune)
        {
            // Newly active -- brand-new note, back below Nyquist, or back above 0 Hz. Restore
            // phase as if this harmonic had been running continuously since note-on at its
            // CURRENT frequency (approximation: exact only if frequency was constant across the
            // inactive gap -- see this section's caveat). fmod keeps sin()'s argument bounded
            // regardless of how long the note has been held.
            const double elapsedPhase = std::fmod(angularFrequency * (double) note.samplesSinceNoteOn,
                                                   juce::MathConstants<double>::twoPi);
            const double phaseRadians = juce::MathConstants<double>::twoPi * note.phases[h] + elapsedPhase;

            note.lastSample[h]       = std::sin(phaseRadians);
            note.secondLastSample[h] = std::sin(phaseRadians - angularFrequency);
        }
        else
        {
            // Already running: recover amplitude/phase per §6.1, unchanged from that section.
            const double cosOld = note.recurrenceCoefficients[h] * 0.5;
            const double sinOld = std::sqrt(std::max(0.0, 1.0 - cosOld * cosOld));
            const double sinNew = std::sin(angularFrequency);

            const double x = note.lastSample[h];
            const double y = (x * cosOld - note.secondLastSample[h]) / sinOld;

            note.secondLastSample[h] = x * cosNew - y * sinNew;
        }

        note.recurrenceCoefficients[h] = 2.0 * cosNew;
        note.harmonicIsAudible[h] = isAudibleNow;
    }

    note.frequency           = newFundamentalFrequency;
    note.activeHarmonicCount = newActiveHarmonicCount;
}
```

`readSample()` gains one line incrementing `note.samplesSinceNoteOn` once per active note per sample
(no per-harmonic cost). `note = ActiveNote{};` in `noteOn()` already resets both new fields to their
defaults (`0` / all-`false`), so note-on itself needs no extra code — and at note-on, `samplesSinceNoteOn
== 0`, so the new phase formula reduces exactly to the old note-on behavior (`phaseRadians = twoPi *
note.phases[h]`), unchanged.

**Caveat, discussed explicitly with the developer before choosing this approach — confirmed, not just
theoretical.** This is an approximation: it assumes the harmonic would have kept running at its
*current* frequency for its entire inactive period, which is exactly correct only if frequency was
constant across that gap. **Tested via a 3-bar MIDI clip (static / wide `coarsePitch` sweep / static)
and found insufficient**: harmonics that momentarily left Nyquist range during the sweep and returned
landed at phases uncorrelated with the harmonics that stayed continuously active, audible as the
sawtooth turning noisy/dispersed — worse with a wider sweep. See §6.6 for the exact fix that replaced
this approach.

- [x] Add `samplesSinceNoteOn` and `harmonicIsAudible` to `ActiveNote`. *(superseded — `samplesSinceNoteOn`
  removed again in §6.6, replaced by `samplesSinceLastRetune`; `harmonicIsAudible` is kept.)*
- [x] Rewrite `retuneHarmonics()` per the combined code block above (covers both §6.4 and §6.5).
  *(superseded by §6.6's version of this same function.)*
- [x] Add the `++note.samplesSinceNoteOn` increment to `readSample()`'s per-note loop. *(superseded —
  see §6.6.)*
- [x] **Verify — manual**: tested via the 3-bar sweep clip described above; confirmed insufficient,
  motivating §6.6.

### 6.6 — Exact reactivation phase via a live phase accumulator

**Why the approximation can't be patched, only replaced.** §6.5's formula only knows a harmonic's
*current* frequency and total elapsed time since note-on — it has no record of the frequencies that
harmonic actually passed through while dormant. There's no small correction that fixes this; the only
way to get the reactivated phase right is to keep tracking *something* for every harmonic, continuously,
even while it isn't sounding — the exact alternative §6.5 originally deferred.

**Fix.** Add a live phase accumulator per harmonic, advanced at every retune (not every sample) using
cheap arithmetic only — one multiply-add and a wrap, no trig call — for **all 512 harmonics
unconditionally**, whether currently active, silenced, or beyond Nyquist. Because it's updated on every
retune using whatever frequency was actually in effect since the previous one, it stays exactly correct
for a dormant harmonic's true path, not an approximation of it. Reactivation then reads this accumulator
instead of guessing from elapsed note-on time. This replaces `samplesSinceNoteOn` — that field is
removed; a note-scoped `samplesSinceLastRetune` (reset every retune, incremented every sample) is what
the accumulator advance needs instead. `frequencyOffsetAtLastRetune` is new: `frequencyOffset` can itself
change between retunes, so the accumulator advance needs to know what it *was* during the just-elapsed
interval, not what it is now (`note.frequency` already serves this role for the fundamental — no new
field needed for that half).

```cpp
// ActiveNote (OvertoneEngine.h) changes:
// - remove samplesSinceNoteOn (§6.5, superseded)
// - add:
std::uint64_t samplesSinceLastRetune = 0;              // resets every retuneHarmonics() call
double frequencyOffsetAtLastRetune = 0.0;               // frequencyOffset as of the last retune
std::array<double, Constants::harmonicAmount> phaseAccumulator{}; // radians, tracked for every
                                                                     // harmonic regardless of activity
```

```cpp
void OvertoneEngine::retuneHarmonics(ActiveNote& note, double newFundamentalFrequency)
{
    // Advance every harmonic's live phase accumulator by however long it's been since the last
    // retune, using the frequency that was ACTUALLY in effect during that interval (note.frequency
    // / note.frequencyOffsetAtLastRetune, not yet overwritten below) -- cheap arithmetic only, no
    // trig, so a currently-dormant harmonic's accumulator still tracks its true frequency path.
    const double elapsedSamples = (double) note.samplesSinceLastRetune;
    if (elapsedSamples > 0.0)
    {
        for (int h = 0; h < Constants::harmonicAmount; ++h)
        {
            const double oldHarmonicFrequency = note.frequency * (h + 1) + note.frequencyOffsetAtLastRetune;
            const double oldAngularFrequency  = juce::MathConstants<double>::twoPi * oldHarmonicFrequency / sampleRate;
            note.phaseAccumulator[h] = std::fmod(note.phaseAccumulator[h] + oldAngularFrequency * elapsedSamples,
                                                  juce::MathConstants<double>::twoPi);
        }
    }

    const int frequencyOffset        = roundToInt(tuningParams.frequencyOffset->load());
    const int newActiveHarmonicCount = computeActiveHarmonicCount(newFundamentalFrequency);
    const int previouslyActiveCount  = note.activeHarmonicCount;

    for (int h = 0; h < newActiveHarmonicCount; ++h)
    {
        const double harmonicFrequency = newFundamentalFrequency * (h + 1) + frequencyOffset;
        const bool isAudibleNow = ParameterConfigs::frequencyOffsetAliasingEnabled || harmonicFrequency > 0.0;

        const double angularFrequency = juce::MathConstants<double>::twoPi * harmonicFrequency / sampleRate;
        const double cosNew = std::cos(angularFrequency);

        const bool wasActiveLastRetune = (h < previouslyActiveCount) && note.harmonicIsAudible[h];

        if (!isAudibleNow)
        {
            note.lastSample[h] = 0.0;
            note.secondLastSample[h] = 0.0;
        }
        else if (!wasActiveLastRetune)
        {
            // Newly active: read the live-tracked accumulator instead of guessing from elapsed
            // note-on time -- correct even though this harmonic may have been dormant, since it
            // was advanced above along its real frequency path.
            const double phaseRadians = juce::MathConstants<double>::twoPi * note.phases[h] + note.phaseAccumulator[h];
            note.lastSample[h]       = std::sin(phaseRadians);
            note.secondLastSample[h] = std::sin(phaseRadians - angularFrequency);
        }
        else
        {
            // Already running: recover amplitude/phase per §6.1, unchanged from that section.
            const double cosOld = note.recurrenceCoefficients[h] * 0.5;
            const double sinOld = std::sqrt(std::max(0.0, 1.0 - cosOld * cosOld));
            const double sinNew = std::sin(angularFrequency);

            const double x = note.lastSample[h];
            const double y = (x * cosOld - note.secondLastSample[h]) / sinOld;

            note.secondLastSample[h] = x * cosNew - y * sinNew;
        }

        note.recurrenceCoefficients[h] = 2.0 * cosNew;
        note.harmonicIsAudible[h] = isAudibleNow;
    }

    note.frequency                   = newFundamentalFrequency;
    note.activeHarmonicCount         = newActiveHarmonicCount;
    note.frequencyOffsetAtLastRetune = (double) frequencyOffset;
    note.samplesSinceLastRetune      = 0;
}
```

`readSample()`'s `++note.samplesSinceNoteOn` (§6.5) becomes `++note.samplesSinceLastRetune`. At note-on,
`note = ActiveNote{};` zeroes everything including `samplesSinceLastRetune`, so the advance loop's
`elapsedSamples > 0.0` guard skips it entirely on the very first call — `phaseAccumulator` stays all-zero
and the "newly active" branch reduces to exactly the original note-on formula
(`phaseRadians = twoPi * note.phases[h]`), unchanged.

Note that this loop runs unconditionally for continuously-active harmonics too, even though their phase
is *also* tracked exactly via §6.1's recurrence-recovery — redundant work, but the simpler, flat-cost
design (uniform for all 512 harmonics, no bookkeeping over which ones need it) was chosen deliberately
over a cheaper-but-more-complex "only track dormant harmonics" alternative.

**Cost, stated plainly.** This adds a real per-retune cost across all 512 harmonics regardless of
activity — up to one multiply-add-and-wrap each. In `SampleAccurate` mode with continuous modulation,
retunes can happen every sample, so this is a genuine, permanent tax on top of what Chapter 3's
`activeHarmonicCount` was built to avoid — though only cheap arithmetic, not the `cos()`/`sin()` calls
that dominate Appendix D's cost analysis. Accepted deliberately: correctness under real pitch-bend
use (confirmed broken without it) outweighs this cost until profiling says otherwise.

- [x] Remove `samplesSinceNoteOn` from `ActiveNote`; add `samplesSinceLastRetune`,
  `frequencyOffsetAtLastRetune`, and `phaseAccumulator`.
- [x] Rewrite `retuneHarmonics()` per the code block above (the accumulator-advance loop, plus the
  "newly active" branch now reading `phaseAccumulator[h]` instead of the elapsed-time approximation).
- [x] Change `readSample()`'s increment from `++note.samplesSinceNoteOn` to `++note.samplesSinceLastRetune`.
- [x] **Verify — regression**: `python scripts/run_null_tests.py tests/audio/overtone_tests.json
  --details` — both baselines still bit-identical (RMS diff 0.000000). Confirms the accumulator-advance
  loop is inert at rest (default tuning never triggers a real retune, so `elapsedSamples == 0` every
  time the loop's guard is checked).
- [x] **Verify — manual**: re-run the exact 3-bar test clip that surfaced this bug (static / wide
  `coarsePitch` sweep / static). The waveform in bar 3 should be a clean sawtooth again, matching bar 1,
  regardless of how wide the sweep was. Confirmed: "we now have correct pitch behavior with automations."

### Chapter 6 wrap-up

- [x] **Verify — regression** (§6.1/§6.2/§6.4; §6.6 needs its own re-run once implemented — see above):
  `python scripts/run_null_tests.py tests/audio/overtone_tests.json --details` — both baselines still
  bit-identical (RMS diff 0.000000). At `frequencyOffset = 0`, every harmonic's frequency is positive
  regardless of `frequencyOffsetAliasingEnabled`'s value, so §6.4's new code paths are inert at rest,
  same reasoning as §6.1/§6.2.
- [x] **Verify — manual, full pass**: with §6.1–§6.4 and §6.6 all in place (§6.5 superseded), re-run the
  Chapter 5 functional check (hold a note, sweep `coarsePitch` live under both `SampleAccurate` and
  `Periodic`) and confirm the "harmonic returns after crossing back below Nyquist" report (already
  confirmed as §6.1's bug, not independent) is resolved. All confirmed by the developer. A further bug
  (peak-level swings from `frequencyOffset`) was found, investigated empirically, and classified as
  intentional/inherent behavior — see the matching Known Issues entry; no code change from it.
- [x] Commit: combined with Chapter 5 into one commit, "Add live sample/periodic retuning and fix five
  correctness bugs found testing it" (`8cbc7dd`).

---

## Chapter 7 — New test coverage for non-default tuning

The existing two null-test cases (`overtone_tests.json`) only exercise default tuning (all 5
parameters at 0/0/0/0.0/0), so they regression-test "unchanged behavior" but not "the formula is
actually correct." This closes that gap.

- [x] Author a new preset fixture with non-default tuning — e.g. `octave=+1, semitone=+7, cent=+50,
  coarsePitch=+3.5, frequencyOffset=+100` — following the existing `tests/presets/init_overtone.xml`
  format (`PresetSerializer::saveXmlFile`/`loadXmlFile`). Use
  `python scripts/run_null_tests.py --write-default-preset <path>` as a starting fixture, then hand-edit
  the tuning parameter values in the written XML.
- [x] Add a new entry to `tests/audio/overtone_tests.json` referencing that preset, e.g.:
  ```json
  {
    "name": "C4, non-default tuning (octave/semitone/cent/coarsePitch/frequencyOffset all active)",
    "preset": "tests/presets/tuned_overtone.xml",
    "settings": "tests/settings/default.json",
    "note": 60,
    "duration": 2.0,
    "sampleRate": 44100,
    "diffWindowSize": "auto",
    "baseline": "tests/audio/baselines/C4_tuned_2sec.wav"
  }
  ```
- [x] Generate and manually sanity-check the first render (compute the expected frequency by hand
  from §computeTunedFrequency's formula and confirm the rendered fundamental matches, e.g. via a
  spectrum view or the `--details` worst-window output) before approving it as the baseline —
  approving an unreviewed render would bake in a bug as if it were "correct," permanently. **Drift
  note**: since §6.2, `computeTunedFrequency()` only covers octave/semitone/cent/coarsePitch —
  `frequencyOffset` is added per-harmonic afterward, so the sanity check used both parts:
  `computeTunedFrequency(60)` with octave=1/semitone=7/cent=50/coarsePitch=3.5 gives a fundamental of
  ≈987.77Hz (B5, exactly 23 semitones above C4 — 12+7+0.5+3.5), then harmonic 0's actual frequency is
  987.77 + 100 = 1087.77Hz. An FFT of the rendered baseline found its dominant peak at 1087.43Hz and a
  second cluster at ≈2077Hz (matching harmonic 1: 2×987.77+100 = 2075.54Hz) — both within one FFT bin's
  resolution (~5.4Hz at N=8192, sr=44100) of the hand-computed values, confirming the per-harmonic
  additive-offset formula is correct, not silently collapsed back to a plain harmonic series.
- [x] Once confirmed correct: `python scripts/run_null_tests.py tests/audio/overtone_tests.json
  --approve <index>` to write the baseline.
- [x] Commit: "Add a non-default-tuning null-test case and baseline" (`c910561`).

---

## Documentation updates (do alongside the chapter that motivates each one)

- [x] `docs/conventions.md` — add a note (near the existing Manager/Factory `getInstance()` entry)
  that a **flat inline switch in the relevant `*Configs.h`** (this plan's
  `ParameterConfigs::pitchUpdateStrategy`) is the preferred pattern for a small, closed set of
  dev-facing behavior options — reserve the Manager/singleton pattern for cases needing per-key
  runtime registration, not a fixed handful of engine-wide constants.
- [x] `docs/glossary.md` — add:
  - **`activeHarmonicCount`** — the count of harmonics below Nyquist for a note's current frequency;
    recomputed only on retune, never per-sample.
  - **`PitchUpdateStrategy`** — which cadence the engine uses to push a newly-read tuned frequency
    into a sounding note's DSP state (`SampleAccurate` vs `Periodic`).
  - **Read cost vs. apply cost** — reading a parameter (cached atomic pointer) is ~free; *applying* it
    to DSP state (here, `retuneHarmonics()`'s `cos()` calls) is the actual cost center.
- [x] `docs/lessons.md` (via `scripts/manage_lessons.py`) — five entries captured, expanded from the
  original two once the full extent of Chapter 6's debugging was known:
  1. Harmonic volume/phase were being read *conditionally* (gated by the same Nyquist check as the
     expensive coefficient math) — harmless when frequency never changed post-note-on, but a silent
     mute bug waiting for retuning to expose it.
  2. A coefficient-only swap does not preserve amplitude even for a continuously-active harmonic (not
     just on reactivation) — the deeper, more general finding behind §6.1, superseding the plan's
     original narrower framing of this lesson.
  3. An elapsed-time-since-note-on phase approximation for reactivation breaks under real modulation,
     since it has no record of the actual frequency path taken while dormant (§6.5 → §6.6).
  4. A "got louder" report isn't automatically an amplitude bug — check RMS vs. peak separately before
     assuming energy is being manufactured (the `frequencyOffset` peak-swing investigation).
  5. A draggable control's sensitivity constant must scale *inversely* with its parameter's range to
     keep per-step drag distance consistent — the octave slider bug (§6.3).
- [x] `TODO.txt` — delete line 17 once Chapter 7 is verified.

---

## Known issues / follow-ups (for whatever plan comes next)

- **`frequencyOffset` can swing peak level substantially (observed up to +13dB) — investigated,
  confirmed intentional/inherent, not a bug.** Surfaced during Chapter 6 manual testing (D#3, 5-bar
  clip, `frequencyOffset` automated from min to max and, separately, max to min — both directions read
  the same peak). Empirically verified via a set of static (non-automated) renders at several offset
  values: RMS stayed flat across every case (±0.02dB) — confirming §6.1's exact per-harmonic amplitude
  preservation is working correctly and no energy is being manufactured — while peak varied
  non-monotonically by several dB to over 8dB depending on the specific offset, settling to its new
  level almost immediately and staying flat afterward (not a runaway/growing effect). Root cause: the
  default preset's harmonic phases (alternating 0.5/0.0 by parity — the standard alternating-sign
  sawtooth construction) are tuned for a low peak-to-RMS crest factor; a constant Hz `frequencyOffset`
  applied uniformly breaks the exact-integer frequency ratios that relationship depends on, landing on a
  different (but still bounded) phase relationship with a different, sometimes much higher, peak. The
  developer's call: mark as intentional behavior, to be caught by the planned global normalize button in
  the output section rather than fixed here — no code change needed.
- **Parameter properties (step size, etc.) are hardcoded rather than centralized.** Surfaced while
  investigating the "SampleAccurate sounds batched" report (Chapter 6): `coarsePitch`'s 0.01 step size
  comes from JUCE's `AudioParameterFloat` default and isn't recorded anywhere in `ParameterConfigs.h`
  the way min/max/default are. Worth a dedicated pass auditing all parameters for similar
  not-yet-centralized properties and folding them into `ParameterConfigs.h` alongside the existing
  min/max/default entries — not attempted here, out of scope for a bug-fix chapter.
- **Negative harmonic frequencies from a large negative `frequencyOffset` on a low fundamental** — the
  concern raised when §6.2 landed (a low-indexed harmonic going negative would break the "prefix"
  invariant `activeHarmonicCount` depends on) turned out to be resolvable without breaking that
  invariant: §6.4/§6.5's `frequencyOffsetAliasingEnabled = false` path silences a non-positive-frequency
  harmonic in place (zeroed state) rather than excluding it from the loop, so `activeHarmonicCount`
  stays a true contiguous prefix and the Appendix D §D.3 SIMD-readiness note still holds — a silenced
  harmonic just contributes `0` to a future vectorized sum, no masking needed. Resolved, not deferred.
- **Resolved — no longer an open issue.** §6.5's approximate reactivation-phase fix was flagged by the
  developer as something to watch, tested explicitly via a 3-bar static/sweep/static MIDI clip, and
  confirmed to break under completely ordinary pitch-bend use (not just a theoretical long-term risk).
  §6.6 replaced it with an exact live phase accumulator tracked for all 512 harmonics regardless of
  activity, at the cost of a small permanent per-retune tax across all harmonics (cheap arithmetic only,
  not trig) — accepted deliberately, correctness over that cost until profiling says otherwise. Kept
  here as a record of what was tried and why the first approach wasn't enough, not as a pending
  follow-up.
- **`Staggered` strategy (round-robin, one harmonic per sample) was designed but deliberately not
  built in this pass.** The developer's own read on it: it doesn't reduce *how often* a parameter is
  read (that's already free), it reduces *how often the expensive per-harmonic `cos()` re-derivation
  happens*, by spreading up to 512 recomputes across a ~512-sample window instead of doing them all at
  once — trading a bounded per-sample cost for allowing individual harmonics to lag the target
  frequency by up to one window (~11.6ms). Worth building once `SampleAccurate`/`Periodic` are
  measured and a cheaper-but-still-live option is wanted for high-polyphony/high-harmonic-count cases.
- **No user-facing (or even config-file-facing) way to choose a strategy yet** — both
  `pitchUpdateStrategy` and the voice-stealing policy (Chapter 0) are hardcoded constants for now, by
  the developer's own explicit choice for this pass. Both were deliberately written as small,
  self-contained decision points (`allocateNote()`, the `switch` in `processBlock()`) specifically so
  a future selector doesn't require hunting the logic down — flagged per the developer's "future
  behavior selection" comment on voice-stealing, and applies equally to the retune strategy.
  Research doc Appendix B already flags "UI/UX for choosing a strategy" as its own unresolved design
  question.
- **No profiling/benchmarking infrastructure was built here.** The developer mentioned wanting
  "demos to do actual benchmarking of each of these systems" — that's the research doc's own
  Appendix B flame-graph-profiling note, not something this plan attempts. Once `SampleAccurate` vs.
  `Periodic` (and later `Staggered`) exist side by side, a real profiling pass comparing them at
  realistic polyphony/harmonic-count settings is the natural next step.
- **Global tuning reference (A4=440Hz) is still hardcoded** via
  `juce::MidiMessage::getMidiNoteInHertz()` — untouched here per the research doc's own note;
  revisit only if/when `plugin-vision.md` §17's Global key-scale concept gets its own pass.

---

## Appendix D — Cost-center breakdown and a genuinely new optimization lever (follow-up discussion, 2026-07-13)

This appendix captures a follow-up conversation that happened right after this plan was written, before
any of it was implemented. It answers three questions that came up: whether a phase-accumulator
oscillator (mentioned loosely in earlier discussion) applies to Overtone as it exists today; a rough
worst-case cycle-cost breakdown across the engine's three cost centers; and what an *optimized* target
for each of those centers would look like. None of what follows is scheduled as checkboxes in this
plan — it's a record for whatever performance-focused plan comes next, in the same spirit as the
"Known issues" section above.

### D.1 — Phase-accumulator: what it is, and why it doesn't apply to Overtone as-is

A phase accumulator is the standard way a *single* oscillator generates a periodic wave: track one
scalar `phase`, advance it by `frequency / sampleRate` each sample (wrapping at 1.0), and read the
waveform via a table lookup or `sin()` call:

```cpp
phase += frequency / sampleRate;
if (phase >= 1.0) phase -= 1.0;
float output = lookupTable(phase); // or std::sin(phase * twoPi)
```

Frequency and the generated sample are fully decoupled — retuning is an O(1) increment change, no trig
call needed. This is the natural design for the not-yet-built Wavetable/Basic oscillator types
(research doc Chapter 2), and it's where the "sample-accurate retuning is basically free" intuition
that sparked this whole plan's original research actually comes from.

**It doesn't map onto Overtone's current engine**, because Overtone doesn't use a phase accumulator —
each harmonic is a two-pole recurrence, `y[n] = 2cos(θ)·y[n-1] - y[n-2]`. That recurrence is *also* a
cheap way to generate an exact sine per sample (one multiply-add, no table, no interpolation error),
but it buys that cheapness by baking frequency directly into the coefficient — there's no separate
phase variable to retarget. Retuning necessarily means recomputing `2cos(θ)`, i.e. a trig call per
harmonic. This is the root cause of everything in §D.2/D.3 below.

Rebuilding Overtone as 512 independent phase-accumulators instead of 512 resonators is architecturally
possible and would make retuning free — but it's a full swap of the generation strategy for a working,
tested engine (trading exact-sine/no-table for table-lookup-plus-interpolation), not a tweak. The
research doc's own composability table (§1.5) already filed this as "speculative, long-horizon...
build that muscle on Wavetable/Basic first" — this follow-up conversation didn't change that
conclusion, just confirmed the reasoning behind it explicitly.

### D.2 — Worst-case cost breakdown (32 voices × 512 active harmonics, current unoptimized code)

Rough, back-of-envelope, not measured — real numbers depend on compiler codegen, cache behavior, and
how many harmonics/voices a given patch actually uses simultaneously. Useful for relative comparison,
not as a hard spec.

| Cost center | What it does | Cycles/sample (worst case) |
|---|---|---|
| Audio generation (`readSample()`) | 32×512 = 16,384 harmonic recurrence updates, scalar multiply-add | ~33,000–49,000 |
| Parameter read (dirty-check, every sample regardless of strategy) | 5 cached atomic loads + 5 float compares | ~10–20 (negligible) |
| Retune apply (`retuneHarmonics()`, only when a tuning param actually changed) | 32×512 = 16,384 `std::cos()` calls | ~246,000–655,000 |

Two very different regimes fall out of this: with parameters static, retune-apply cost is ~zero (the
dirty-check gate means it never fires) and the engine is ~100% audio generation. With parameters
changing every sample (continuous `SampleAccurate` modulation at worst-case polyphony), retune-apply
cost is **roughly 5–15x larger than audio generation itself** — it dominates everything else the
engine does. This is the real number behind why the research doc treats `SampleAccurate` as
"economically risky without measurement."

### D.3 — Optimization levers and targets per cost center

- **Audio generation** — FMA (fusing the recurrence's multiply+subtract into one instruction) plus
  double-lane SIMD across the harmonic loop (AVX2, 4-wide double; research doc §1.3 already notes this
  loop is SIMD-ready — contiguous structure-of-arrays, no masking needed thanks to the Nyquist-prefix
  property). Realistic target: **~10,000–15,000 cycles/sample (~3x)**, no precision compromise.
- **Parameter read** — already at the floor once cached atomic pointers exist (this plan's Chapter 1).
  Nothing further worth doing here; it's a rounding error next to the other two centers regardless.
- **Retune apply — the standout finding of this discussion.** `cos((h+1)θ)` for consecutive harmonics
  obeys the same Chebyshev angle-recurrence identity Overtone's own resonator already exploits for
  audio generation: `cos((n+1)θ) = 2cos(θ)·cos(nθ) - cos((n-1)θ)`. That means **one** `std::cos()` call
  per note per retune is enough to seed all 512 harmonics' coefficients — the remaining 511 come from
  cheap multiply-subtracts, not trig calls:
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
  This is exact, not an approximation, and since it's reseeded from a real `std::cos()` call at every
  retune, error doesn't compound across retunes the way the long-sustain audio-thread drift problem
  does — even float would be adequate here, though there's no reason not to keep double. Combined
  optionally with SIMD across the (up to 32) voices — since each voice runs the same recurrence
  independently, just with a different `θ` — realistic target: **~50,000–65,000 cycles/sample
  (~6–10x)**, bringing retune-apply cost down to roughly the same order of magnitude as an optimized
  audio-generation loop, rather than 5–15x larger than an unoptimized one.
  - Note this doesn't eliminate the *phase* re-initialization (`std::sin(phaseRadians)`) needed for
    harmonics newly crossing into the active range (Chapter 4's `h >= previouslyActiveCount` branch) —
    that's a different per-harmonic value (`phases[h]`) unrelated to `θ`'s recurrence, and typically
    only a small subset of harmonics per retune, so it stays cheap regardless.
  - `juce::dsp::FastMathApproximations::cos()` (or a SIMD-vectorized polynomial approximation) is a
    fallback/complementary lever if the recurrence trick alone isn't sufficient in practice — but given
    the recurrence trick already removes ~511/512 of the transcendental calls, it's likely unnecessary.

### D.4 — Where this goes next

None of D.1–D.3 is in scope for this plan's own checkboxes — this plan wires correctness and live
retuning; the Chebyshev-recurrence optimization belongs in a future performance-focused plan, once
`SampleAccurate`/`Periodic` exist and can actually be profiled with and without it. Recommended order:
finish this plan (through Chapter 7) → measure `SampleAccurate` vs `Periodic` at realistic settings →
if `SampleAccurate`'s cost is still a concern, apply the Chebyshev-recurrence optimization first (it
directly attacks the dominant cost center identified above) before reaching for SIMD or `Staggered`.
