# psy-2: Default saw level

**FINISHED.** Order: psy-1 to psy-8.

Stops the default sawtooth reaching +1.85 dB.

## Status

- Last completed: chapter 3, all chapters done.
- Next: psy-3.
- Drift: `WaveformComputedViewComponent` derives its reference from the defaults, so only its comment changed.
- Unapproved: `C4_aliased_1sec.wav` needs the hand-flipped flag, so it still holds the old level; `bench_overtone.xml` and `bench_eight_generators.xml` have no recipe and keep the 0.67 series, which only timing reads.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Parameters/DomainStateConfigs.h` | The series gain. |
| `src/Generate/Overtone/Units/HarmonicEditor.cpp` | Reads it at both `0.67` sites. |
| `src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h/.cpp` | Comment and any scale tied to the old series. |
| `src/Tests/UnitTests/*` | Copies of 0.67, new level test. |
| `tests/presets/*.xml`, `tests/audio/baselines/*` | Regenerated. |

## Chapter 1: Series

The saw's peak is 1.852 × the series gain, so 0.54 sits at 0 dB, and every later gain stage is unity at defaults.

```cpp
// DomainStateConfigs, public
/** The standard series' first harmonic; the default saw peaks at about full scale with it. */
static constexpr float standardSeriesGain = 0.54f;
```

- [x] Test first in `GeneratorBankTests`: one default voice at C2 peaks at or below 1.001 and above 0.97 through the whole mixer path.
- [x] Replace `0.67` in `harmonicVolumeDefault()`, both `HarmonicEditor.cpp` sites and the test helpers with `standardSeriesGain`, and rewrite the comments that name 0.67.
- [x] Read `WaveformComputedViewComponent`, and derive its absolute scale from the new series if it stores a number.
- [x] Search `src` for `0.67`, and leave no series site behind.

## Chapter 2: Baselines

A scripted level check replaces a listen, because the change is one gain.

- [x] Regenerate every preset derived from the default state with `run_null_tests.py --write-default-preset` and its recipes.
- [x] For each previously passing case, assert in a scratchpad script that its new RMS is 0.806 of the old baseline within 0.1 %.
- [x] Approve the cases that pass that check, and record any that do not in Status, unapproved.

## Chapter 3: Close

- [x] Run every unit test, run the screenshot suite once, approve what only moved with the bars, and run `check_comments.py`.
- [x] Add a lesson that a saw's peak is 1.852 × its series gain, and commit `fix(generate): default saw peaks at full scale`.
