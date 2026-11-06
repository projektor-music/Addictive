# psy-8: Disperser insert and the bass patch

**FINISHED.** Order: psy-1 to psy-8.

Adds the phase-only disperser, then proves the set with a psytrance bass patch.

## Status

- FINISHED: all three chapters.
- Peak: `psy_bass_1sec` peaks at 0.5707, -4.87 dBFS.
- Benchmark recorded: psytrance bass takes 12.26 % at 1 voice; existing cases moved -7.7 % to +5.3 %.
- Unapproved: `insert_disperser_2sec` and `psy_bass_1sec` await a listen before `--approve`.
- Drift: the runner gained `noteIntervalMs` and `noteLengthMs`, so a case can sequence notes.
- Drift: `createEditor` also takes `HarmonicChainState& chain`, and `paintPreview` reads `params.options` for the menus.
- Drift: the suite sits at its cap of 61 files, so any new test file goes into an existing file unless the developer raises it.

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/Overtone/Inserts/DisperserInsert.h/.cpp` | New. |
| `src/Generate/Overtone/Inserts/HarmonicInsertType.h/.cpp` | `Disperser = 3`, count 3. |
| `src/Tests/NullTestRunner.cpp`, `tests/audio/*.json`, `tests/presets/` | Recipes. |
| `src/Manual/ManualAnchors.h`, `res/manual/disperser.md`, `contents.md` | Entries. |
| `src/Tests/UnitTests/EffectsDspTests.cpp` | Cases, since the suite sits at its cap. |
| `docs/plugin-vision.md` | §21 status. |

## Chapter 1: Insert

Amount is the slot's Phase depth, so 100 % runs `stageCount` all-pass stages, and Phase Cycles turns the delay into a real onset for the zap.

```cpp
// src/Generate/Overtone/Inserts/DisperserInsert.h
/** A cascade of all-pass stages over each voice's harmonics, on phase alone. */
class DisperserInsert final : public HarmonicInsert
{
public:
    /** Generic parameter rows. */
    enum Parameter { Frequency, Pinch };

    /** All-pass stages at 100 % Amount. */
    static constexpr int stageCount = 8;

    /** Does nothing: the whole effect is per voice. */
    void apply(CookedArrays&, const InsertDepths&, const InsertParams&) const noexcept override {}

    [[nodiscard]] bool respondsPerVoice() const noexcept override { return true; }

    void applyToVoice(const VoiceResponseInput& input, const InsertDepths& depths, const InsertParams& params,
                      VoiceResponse& response) const noexcept override;

    /** One stage's unwrapped phase at `hz` in radians, falling from 0 through -pi at `frequencyHz` to -2 pi. */
    [[nodiscard]] static double stagePhase(double frequencyHz, double q, double sampleRate, double hz) noexcept;

    [[nodiscard]] static juce::String displayName();
    [[nodiscard]] static InsertDescription describe();

    /** The delay in cycles across log frequency; message thread. */
    static void paintPreview(juce::Graphics& g, juce::Rectangle<int> area, const DomainStateRegistry& state,
                             const InsertParams& params, int block, int generator);
};
```

| Parameter | Unit | Display | Default | Map |
|---|---|---|---|---|
| Frequency | Hertz | 20..20000 log | 0.533 (800 Hz) | 20 × 1000^p |
| Pinch | Normalised | 0.5..16 log | 0.4 | 0.5 × 32^p |

- `cycles = stageCount × phaseDepth × -stagePhase / 2π`.
- With Phase Cycles off, `phases[h] -= cycles`; with it on, `onsetCycles[h] += cycles`.
- Targets are phase alone, with `showsPhaseDepth`, `hasExpandedEditor` and `hasPhaseCycles` true.
- `stagePhase` takes `arg` of `SvfCore::response` at `AllPass`, and subtracts 2π above `frequencyHz`.

- [x] Test first: `stagePhase` falls monotonically from 0 to -2π; volumes come back untouched; Amount 0 leaves phases at 0; Phase Cycles delays a harmonic above Frequency more than one far below it.
- [x] Add `Type::Disperser = 3`, set `libraryCount` to 3, and add the switch and `createEditor` cases.
- [x] Add the `disperser` anchor and the manual page, and run `ManualCoverageTests`.

## Chapter 2: Bass patch

The patch is the set's acceptance test, so every control it touches must be reachable from the interface.

- [x] Add recipe `insert_disperser` at C2 with Phase Cycles on, as a NEW case.
- [x] Add recipe `psy_bass`: Voices 1, one Overtone saw, Filter Low Pass 24 dB at 300 Hz with key track 100 %, an added envelope on cutoff with 90 ms decay reaching 1500 Hz, Disperser at 800 Hz and Amount 50 %, anchor amp envelope 2 ms attack, 110 ms decay, -60 dB sustain and 20 ms release, and one distortion on the patcher with both filter toggles off.
- [x] Add a NEW case playing eight 1/16 notes at 145 BPM on E1, and a bench case on the same preset.
- [x] Read the rendered case in a scratchpad script, and record its peak in Status.

## Chapter 3: Close

- [x] Run `LayoutLintTests`, every unit test, null tests and pluginval, run the screenshot suite once, check the images against the design standard, and run the benchmark with `--compare --record`.
- [x] Add "Psytrance bass patch" to `docs/plugin-vision.md` §21 as an acceptance item with "Status: BUILT by the psy set".
- [x] Update `docs/structure.md`, append human docs without reading them, run `check_comments.py` and `check_doc_links.py`, and commit `feat(generate): disperser insert and the bass patch`.
