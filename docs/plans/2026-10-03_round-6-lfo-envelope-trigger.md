# Round 6 — The LFO's Envelope trigger mode

A fourth trigger mode, **Envelope**: each voice plays the LFO's curve once from its note-on and then
holds the curve's end value.

## Status

- Last completed: chapter 1 (the plan is finished).
- Next: round-7, `2026-10-03_round-7-waveform-view-bar.md`.
- Drift: none known.

## Decisions

- Envelope is per-voice like Note, restarts at note-on like Note, and differs only in stopping at the end of one cycle instead of wrapping.
- It holds the curve's value at phase 1 until the next note-on, the usual one-shot LFO behaviour.
- It is appended as value 3, because the trigger entry is stored as a number and its order is frozen.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/Lfo/LfoTiming.h` | `LfoTrigger::Envelope`, `triggerMax` |
| `src/Core/Parameters/DomainStateConfigs.h` | `lfo1TriggerMax`, doc lines |
| `src/Modulation/Lfo/LfoOscillator.h` / `.cpp` | One-shot phase |
| `src/Modulation/Lfo/LfoComponent.cpp` | Menu label |
| `src/Tests/UnitTests/LfoOscillatorTests.cpp` | One case |
| `docs/glossary.md`, `docs/human-documentation/` | Trigger mode |

## 1. Envelope mode

- [x] Append `Envelope  = 3  // Each voice plays one cycle from its note-on, then holds the curve's end` to `LfoTrigger`, and set `LfoTiming::triggerMax` to `(int) LfoTrigger::Envelope`.
- [x] Set `DomainStateConfigs::lfo1TriggerMax` to `3.0f` and change its doc line to name `LfoTrigger::Envelope`, and `lfo1TriggerID`'s doc line to "Which of the four LfoTrigger values".
- [x] Write the test first in `LfoOscillatorTests.cpp` (rule 1: DSP math): at 1 Hz in Envelope mode, `noteOn(0)`, advance 1.5 seconds of samples, and `expectEquals(lfo.getPhase(0), 1.0f)`; then `noteOn(0)` returns it to 0.
- [x] In `LfoOscillator::advance()`, advance each voice phase as `juce::jmin(1.0f, phase + increment)` when the trigger is Envelope, and `wrapPhase(phase + increment)` otherwise; read `currentTrigger()` once above the loop.
- [x] In `getPhase()` and `isPerVoice()`, treat Envelope exactly like Note; update the class comment and both doc lines to say "Note or Envelope".
- [x] Add `"Envelope"` as the fourth entry of `triggerLabels` in `LfoComponent.cpp`.
- [x] Add Envelope to `docs/glossary.md`'s **Trigger mode** entry: one cycle per note-on, then held at the curve's end.
- [x] Run the unit tests; commit `feat(lfo): an Envelope trigger mode that plays one cycle per note`; tick; update Status.
- [x] Update every `docs/human-documentation/` file mirroring a source file this plan changed.
