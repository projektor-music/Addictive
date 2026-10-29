# Round 2026-10-29, plan 6 — remap Phase Cycles: harmonics that start late

Sixth of seven sequenced plans (rt-1 → … → rt-6 → rt-7); finished.

## Status

- **Last completed:** chapters 1 (34751a2) and 2 (dde7027) — plan finished; benchmark --compare: every case at or below baseline (-1.3 % to -10.5 %).
- **Next:** rt-7.
- **Drift:** `insertDepthsFrom()`'s `phaseCycles` defaults to false so existing callers stay unchanged; `renderVoiceHarmonics()` keeps its `const`, since it writes only the note it is handed; the engine's cook snapshot gained `phaseCyclesVersion` so flipping the toggle recooks; `DomainStateRegistryTests` counts the new entry; the manual line went into the Expert section, since remap.md's headings are tied to UI anchors.

## Settled decisions

- Phase Cycles is a per-slot behaviour toggle, off by default, and off keeps today's wrapped phase exactly (developer).
- On, a remap's phase offset (curve × phase amount, up to 10 cycles at 1000 %) is not wrapped: the harmonic starts that many of its own cycles late, silent until then, so a remap can make dispersion-like onsets (developer).
- The delay is applied at note start only; a cook pushed into a sounding voice moves its phase as today and does not restart its onset.
- A delayed harmonic is the undelayed one shifted later in time, so its start phase moves back by the offset and its onset waits offset ÷ its frequency seconds.
- The onset is honoured at render-segment granularity (at most `Constants::modulationChunkSamples`, 32 samples).
- Placing or removing an effect resets the block's toggle to off.
- The toggle is domain state and not modulatable; the phase amount stays the modulatable control.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Parameters/DomainStateConfigs.h` | `chainPhaseCyclesID` entry |
| `src/Generate/Overtone/Inserts/HarmonicChainState.h/.cpp` | toggle accessors |
| `src/Generate/Overtone/Inserts/HarmonicInsert.h` | `CookedArrays::onsetCycles`, `InsertDepths::phaseCycles` |
| `src/Generate/Overtone/Inserts/InsertLibrary.h` | `InsertDescription::hasPhaseCycles` |
| `src/Generate/Overtone/Inserts/RemapInsert.h/.cpp` | delayed phase |
| `src/Generate/Overtone/OvertoneEngine.h/.cpp` | onset arrays, gating, flag read |
| `src/Tests/UnitTests/RemapInsertTests.cpp`, `OvertoneEngineVoiceTests.cpp`, `OvertoneCookTests.cpp` | cases written first, construction sites |
| `res/manual/remap.md` | Phase Cycles entry |
| `docs/glossary.md` | "Phase Cycles" |
| `docs/human-documentation/` mirrors | write-only |

---

## 1. State and the remap's math

The toggle exists in domain state, and a remap with it on reports a delay instead of wrapping.

- [x] `RemapInsertTests.cpp`, written first, category "DSP and tuning math": with `depths.phaseCycles = true`, phase depth 10 and a flat curve at 1, every `onsetCycles[h]` is 10 and every phase is unchanged; with a flat curve at 0.25 the onset is 2.5 and a phase of 0.1 becomes 0.6; with `phaseCycles = false` every onset stays 0 and phases match today's `remappedPhase()`.
- [x] `DomainStateConfigs.h`, after `chainTargetEnableID`: `static inline juce::String chainPhaseCyclesID = "osc1_chain_phase_cycles";` with the doc line "Whether each insert block's remap delays harmonics by whole cycles instead of wrapping its phase, as chainSlotCount elements.", and the entry `{ ParameterScope::Oscillator1, chainPhaseCyclesID, Kind::Bool, chainSlotCount, 1, 0.0f, 1.0f, alwaysZero }` after the target-enable entry.
- [x] `HarmonicChainState.h`:
  ```cpp
  /** Whether block `block`'s Phase Cycles toggle is on; false out of range. */
  [[nodiscard]] bool isPhaseCyclesOn(int block) const;

  /** Turns block `block`'s Phase Cycles toggle on or off; out of range does nothing. */
  void setPhaseCyclesOn(int block, bool on);
  ```
  resolving the entry beside the target-enable one; `place()` and `remove()` also write it off.
- [x] `HarmonicInsert.h`: `CookedArrays` gains `std::array<float, Constants::harmonicAmount>& onsetCycles;` last, documented "How many of its own cycles each harmonic starts late; 0 everywhere unless a Phase Cycles remap ran."; `InsertDepths` gains `bool phaseCycles = false;` documented "Whether the phase depth delays each harmonic's start instead of wrapping its phase."
- [x] `InsertLibrary.h`: `InsertDescription` gains `bool hasPhaseCycles = false;` documented "Whether the effect honours the Phase Cycles toggle, which decides whether the slot menu offers it."; `RemapInsert::describe()` sets it true.
- [x] `RemapInsert.h`, public:
  ```cpp
  /** A Phase Cycles harmonic's start phase: `phase` moved back by `curveValue * depth` cycles, wrapped to 0..1. */
  [[nodiscard]] static float delayedPhase(float phase, float curveValue, float depth) noexcept;
  ```
  `apply()`, when `drivesPhase && depths.phaseCycles`: `arrays.onsetCycles[index] += curveValue * depths.phase` and `arrays.phases[index] = delayedPhase(arrays.phases[index], curveValue, depths.phase)`; otherwise unchanged.
- [x] Every `CookedArrays` brace-initialisation (grep `CookedArrays `, at least `OvertoneEngine.cpp` and `OvertoneCookTests.cpp`) passes an onset array; the engine's is a new member `std::array<float, Constants::harmonicAmount> cookedOnsetCycles {};`, filled with 0 before each chain walk.
- [x] `OvertoneEngine::insertDepthsFrom()` gains a last parameter `bool phaseCycles` copied into the result, and the engine passes block `block`'s `chainPhaseCyclesID` element, read through a handle resolved beside its chain target-enable handle.
- [x] Run `python scripts/run_unit_tests.py --filter RemapInsertTests` behind the rule 6 banner; it passes.
- [x] Commit `feat(overtone): a remap can report harmonic onsets in whole cycles`, tick, update Status.

## 2. The engine holds a harmonic until its onset

A voice keeps a delayed harmonic silent, while its oscillator runs, until its delay has passed.

- [x] `OvertoneEngineVoiceTests.cpp`, written first, category "DSP and tuning math": `OvertoneEngine::onsetSamplesFor(2.5f, 100.0, 48000.0)` is 1200, and it is 0 for an onset of 0 or a frequency of 0 or below.
- [x] `OvertoneEngine.h`, public static:
  ```cpp
  /** How many samples `onsetCycles` of a harmonic at `harmonicFrequency` Hz last, rounded; 0 for no onset or a non-positive frequency. */
  [[nodiscard]] static int onsetSamplesFor(float onsetCycles, double harmonicFrequency, double sampleRate) noexcept;
  ```
- [x] `ActiveNote` gains `std::array<int, Constants::harmonicAmount> onsetSamplesRemaining {};`, `std::array<float, Constants::harmonicAmount> gatedVolumes {};` and `bool onsetPending = false;`, each with a one-line doc.
- [x] In the note-start path holding the `note.phases[h] = rotatedPhaseCycles(cookedPhases[h], cookedRatios[h], note.phaseRoll)` loop, once the voice's fundamental is known, set `onsetSamplesRemaining[h] = onsetSamplesFor(cookedOnsetCycles[h], fundamental * cookedRatios[h], sampleRate)` and `onsetPending` to whether any is above 0; `applyCookedArraysToActiveNotes()` leaves both untouched.
- [x] `renderVoiceHarmonics()` drops its `const`; when `note.onsetPending`, it fills `gatedVolumes[h]` with 0 where `onsetSamplesRemaining[h] > 0` and `volumes[h]` elsewhere, renders with `gatedVolumes`, then lowers every remaining count by `numSamples` (floored at 0) and clears `onsetPending` once all are 0; otherwise it renders with `volumes` as today.
- [x] Run `python scripts/run_unit_tests.py` behind the banner; every suite passes, including `OvertoneEngineAllocationTests`.
- [x] Run `python scripts/run_null_tests.py` behind the banner; every baseline matches, since the toggle is off by default.
- [x] Run `python scripts/run_benchmark.py --compare` behind the banner and note the result in Status.
- [x] `res/manual/remap.md`: add a Phase Cycles entry: "Phase Cycles makes the phase amount delay each harmonic's start by up to ten of its own cycles instead of wrapping it, for dispersion-like onsets."
- [x] `docs/glossary.md`: add "**Phase Cycles** — a remap slot's toggle that turns its phase offset into a start delay of whole harmonic cycles instead of a wrapped phase."
- [x] Update the mirrors.
- [x] Commit `feat(overtone): Phase Cycles delays a remapped harmonic's start`, tick, update Status.
