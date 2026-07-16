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
plain `getMidiNoteInHertz()` at default tuning. Next: Chapter 5 (live retuning via `PitchUpdateStrategy`).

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

- [ ] In `ParameterConfigs.h`, add:
  ```cpp
  enum class PitchUpdateStrategy { SampleAccurate, Periodic };

  inline PitchUpdateStrategy pitchUpdateStrategy = PitchUpdateStrategy::SampleAccurate;
  inline int pitchRetunePeriodSamples = 64; // Periodic only; independent of host buffer size
  ```
- [ ] In `OvertoneEngine.h`, add engine-level state for change-detection and the periodic cursor:
  ```cpp
  std::array<float, 5> lastSeenTuningValues { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
  int samplesSinceLastPeriodicRetune = 0;
  ```
- [ ] Add a dirty-check helper — reading the 5 parameters is free (cached pointers), but the *apply*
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
- [ ] Add the retune-all-notes pass:
  ```cpp
  void OvertoneEngine::retuneAllActiveNotes()
  {
      for (auto& note : activeNotes)
          if (note.isActive)
              retuneHarmonics(note, computeTunedFrequency(note.midiNote));
  }
  ```
- [ ] Wire the strategy dispatch into `processBlock()`'s existing per-sample loop, right before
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
- [ ] **Verify — functional**: with `pitchUpdateStrategy = SampleAccurate`, hold a note (standalone
  build or host) and move `coarsePitch`/`octave` live; confirm pitch changes audibly with no click.
  Repeat with `Periodic` and confirm the same, with a very slightly coarser response (bounded by
  `pitchRetunePeriodSamples`). This is a manual listening check — no automated test covers "does it
  glide smoothly," only "does it render the same bits as before" (Chapter 6 covers that).
- [ ] **Verify — regression**: re-run `python scripts/run_null_tests.py tests/audio/overtone_tests.json
  --details` — with tuning left at defaults for the whole render, no retunes should ever actually fire
  (`tuningParametersChanged()` returns false every check), so output should still match baseline
  exactly regardless of which strategy is active.
- [ ] Commit: "Add live sample-accurate/periodic retuning driven by PitchUpdateStrategy".

---

## Chapter 6 — New test coverage for non-default tuning

The existing two null-test cases (`overtone_tests.json`) only exercise default tuning (all 5
parameters at 0/0/0/0.0/0), so they regression-test "unchanged behavior" but not "the formula is
actually correct." This closes that gap.

- [ ] Author a new preset fixture with non-default tuning — e.g. `octave=+1, semitone=+7, cent=+50,
  coarsePitch=+3.5, frequencyOffset=+100` — following the existing `tests/presets/init_overtone.xml`
  format (`PresetSerializer::saveXmlFile`/`loadXmlFile`). Use
  `python scripts/run_null_tests.py --write-default-preset <path>` as a starting fixture, then hand-edit
  the tuning parameter values in the written XML.
- [ ] Add a new entry to `tests/audio/overtone_tests.json` referencing that preset, e.g.:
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
- [ ] Generate and manually sanity-check the first render (compute the expected frequency by hand
  from §computeTunedFrequency's formula and confirm the rendered fundamental matches, e.g. via a
  spectrum view or the `--details` worst-window output) before approving it as the baseline —
  approving an unreviewed render would bake in a bug as if it were "correct," permanently.
- [ ] Once confirmed correct: `python scripts/run_null_tests.py tests/audio/overtone_tests.json
  --approve <index>` to write the baseline.
- [ ] Commit: "Add a non-default-tuning null-test case and baseline".

---

## Documentation updates (do alongside the chapter that motivates each one)

- [ ] `docs/conventions.md` — add a note (near the existing Manager/Factory `getInstance()` entry)
  that a **flat inline switch in the relevant `*Configs.h`** (this plan's
  `ParameterConfigs::pitchUpdateStrategy`) is the preferred pattern for a small, closed set of
  dev-facing behavior options — reserve the Manager/singleton pattern for cases needing per-key
  runtime registration, not a fixed handful of engine-wide constants.
- [ ] `docs/glossary.md` — add:
  - **`activeHarmonicCount`** — the count of harmonics below Nyquist for a note's current frequency;
    recomputed only on retune, never per-sample.
  - **`PitchUpdateStrategy`** — which cadence the engine uses to push a newly-read tuned frequency
    into a sounding note's DSP state (`SampleAccurate` vs `Periodic`).
  - **Read cost vs. apply cost** — reading a parameter (cached atomic pointer) is ~free; *applying* it
    to DSP state (here, `retuneHarmonics()`'s `cos()` calls) is the actual cost center.
- [ ] `docs/lessons.md` (via `scripts/manage_lessons.py`) — two entries worth capturing once this is
  implemented and working:
  1. Harmonic volume/phase were being read *conditionally* (gated by the same Nyquist check as the
     expensive coefficient math) — harmless when frequency never changed post-note-on, but a silent
     mute bug waiting for retuning to expose it.
  2. A harmonic re-entering the active range after having left it must be treated as a fresh
     activation (phase re-derived from `phases[h]`), not a coefficient-only swap — its old recursion
     state is stale, not paused.
- [ ] `TODO.txt` — delete line 17 once Chapter 6 is verified.

---

## Known issues / follow-ups (for whatever plan comes next)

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
finish this plan (through Chapter 6) → measure `SampleAccurate` vs `Periodic` at realistic settings →
if `SampleAccurate`'s cost is still a concern, apply the Chebyshev-recurrence optimization first (it
directly attacks the dominant cost center identified above) before reaching for SIMD or `Staggered`.
