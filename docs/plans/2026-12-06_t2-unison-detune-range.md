# t2 — Unison detune in percent of a range

Plan 2 of the set t1..t9, run in order t1 → t9.

## Status

- Chapters 1–3 done (17c90ba, 9a25387, 579b466); `DomainStateRegistryTests`' entry count rose to 110 for the Range entry.
- Finished: the screenshot run was shared with t7 and t8; the popup is closed in every key, so no key changed for t2.
- Drift: none found at writing (2026-12-06).

## Decisions

- Detune reads 0–100 %, default 20 %, on a square-law control where half the travel is 25 %, the curve both Serum 2 and Vital were measured to use (developer asked for lower percentages to take more of the knob).
- 100 % puts the outermost copies a whole Range from the pitch, so Range 1 at Detune 20 % sounds exactly as today's 20 cents.
- Range is a per-cell whole number of semitones from 1 to 48, default 1, edited as a draggable, typeable field in the unison popup below Detune; *rejected:* a dropdown of fixed values, which would hold 48 rows.
- The layout version is not bumped, since a stored detune of 20 keeps its sound under Range 1.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Parameters/MixConfigs.h` | `unisonRangeID`, range bounds, detune skew, lane comments |
| `src/Core/Parameters/DomainStateConfigs.h` | declare `mix_unison_range` |
| `src/Core/Parameters/DomainStateEditableParameter.h/.cpp` | `setSkewFactor()` |
| `src/Mix/MixerEngine.h/.cpp` | range handle, detune × range |
| `src/Mix/UI/MatrixCellComponent.cpp` | detune knob in percent with the skew |
| `src/Mix/UI/UnisonPopupComponent.h/.cpp` | Range row, percent Detune row |
| `src/Graphics/Configs/ConfigFactory.cpp` | unison popup height 162 → 188 |
| `src/Tests/UnitTests/MixerEngineTests.cpp` | range case, written first |
| `res/manual/mix.md`, `docs/plugin-vision.md`, `docs/glossary.md` | wording |
| `docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md`, `…/MixConfigs.md`, `…/src/Mix/UI/UnisonPopupComponent.md` | one sentence each |

## 1. Range in the engine

The detune lane becomes a share of a new per-cell Range entry.

- [x] Add to `MixerEngineTests.cpp` the test "a copy's detune is its place times Detune times the cell's Range": the "copies replace…" `Fixture`, count 3, Linear, Detune 50, `mix_unison_range` 12 on cell 0; copy 0 latches −6 semitones, copy 1 0 and copy 2 +6 (`unisonDetuneSemitones`).
- [x] `MixConfigs.h` gains, beside the unison lane constants:

  ```cpp
  /** Int[64], semitones a full Detune reaches per cell, 1..48, default 1. */
  static inline const juce::String unisonRangeID { "mix_unison_range" };

  /** Range's bounds and default, in whole semitones. */
  static constexpr int unisonRangeMin = 1, unisonRangeMax = 48, unisonRangeDefault = 1;

  /** Detune's control skew: half the travel is a quarter of the range, the square law Serum 2 and Vital use. */
  static constexpr float unisonDetuneSkew = 0.5f;
  ```

- [x] `MixConfigs.h`: `unisonID`'s comment reads "Float[64] x stride 4 of unison count, detune in percent of the cell's range, blend, spread."; the lane-range comment reads "count is 1..16, detune 0..100 % of Range, blend and spread in percent."
- [x] `DomainStateConfigs.h`, after the `unisonSpacingID` declaration: `declarations.push_back({ ParameterScope::Mix, MixConfigs::unisonRangeID, Kind::Int, MixConfigs::cellCount, 1, (float) MixConfigs::unisonRangeMin, (float) MixConfigs::unisonRangeMax, unisonRangeDefault });` with `const DefaultGenerator unisonRangeDefault = [](int, int) { return (float) MixConfigs::unisonRangeDefault; };` declared beside `soloUnison`.
- [x] `MixerEngine.h`: the handle list becomes `DomainStateRegistry::Handle cablesHandle, cellModesHandle, unisonHandle, unisonStyleHandle, unisonSpacingHandle, unisonRangeHandle;`, resolved in the constructor from `MixConfigs::unisonRangeID`.
- [x] `MixerEngine::resetVoice`: read `const float range = domainState.get(unisonRangeHandle, cell);` beside `detune`, and latch `(double) place * (double) detune / 100.0 * (double) range` as the copy's semitones.
- [x] Run `python scripts/run_unit_tests.py` behind the banner; the new case and `DomainStateRegistryTests` pass (update an entry count there if it asserts one).
- [x] Commit `feat(mix): unison Range per cell, Detune as its percentage`.

## 2. The controls

Both detune controls read percent on the square law, and the popup gains Range.

- [x] `DomainStateEditableParameter.h` gains, after `setWholeNumbers()`:

  ```cpp
  /** Skews the presented range as juce::NormalisableRange's skew does; 1 is linear, 0.5 puts half the travel at a quarter of the range. */
  void setSkewFactor(float skew) noexcept;
  ```

  and the member `float skewFactor = 1.0f;` after `stepsWhole`, documented "One on every adapter but a skewed control's.".
- [x] `DomainStateEditableParameter::getNormalisableRange()` returns `{ start, end, 1.0f, skewFactor }` for a whole-number range and `{ start, end, 0.0f, skewFactor }` otherwise; every conversion already goes through it.
- [x] `MatrixCellComponent.cpp`: the detune editable is built with `ParameterFormats::Unit::Percent`, 1 decimal, and `detuneEditable->setSkewFactor(MixConfigs::unisonDetuneSkew);`.
- [x] `UnisonPopupComponent.cpp`: `ValueRow` gains `const juce::String* entry;` (nullptr means `MixConfigs::unisonID`) and `float skew;`, and the rows become:

  ```cpp
  const std::array<ValueRow, 5> valueRows {
      ValueRow { "Count",  nullptr, MixConfigs::unisonCountLane,  1.0f, (float) Constants::maxUnisonCount, Unit::Normalised, 0, true,  1.0f },
      ValueRow { "Detune", nullptr, MixConfigs::unisonDetuneLane, 0.0f, MixConfigs::unisonDetuneMax,       Unit::Percent,    1, false, MixConfigs::unisonDetuneSkew },
      ValueRow { "Blend",  nullptr, MixConfigs::unisonBlendLane,  0.0f, MixConfigs::unisonBlendMax,        Unit::Percent,    1, false, 1.0f },
      ValueRow { "Spread", nullptr, MixConfigs::unisonSpreadLane, 0.0f, MixConfigs::unisonSpreadMax,       Unit::Percent,    1, false, 1.0f },
      ValueRow { "Range",  &MixConfigs::unisonRangeID, 0, (float) MixConfigs::unisonRangeMin, (float) MixConfigs::unisonRangeMax, Unit::Semitones, 0, true, 1.0f },
  };

  constexpr std::array<size_t, 7> displayOrder { 0, 1, 4, 5, 2, 3, 6 };
  ```

  (`Unit` is `ParameterFormats::Unit`; display order is Count, Detune, Range, Spacing, Blend, Spread, Style.)
- [x] The constructor resolves each row's handle from `row.entry` (or the unison handle) and calls `setSkewFactor(row.skew)`; `UnisonPopupComponent.h` sets `valueCount = 5`.
- [x] `ConfigFactory.cpp`: the `MixMatrixConfig` popup height 162 becomes 188 (2 × 4 padding + 7 × 24 rows + 6 × 2 gaps).
- [x] Not testable beyond chapter 1: the controls are drag feel and layout.
- [x] Commit `feat(mix): Detune reads percent on a square-law control, and the unison popup gains Range`.

## Layout spec — unison popup at default size

- Popup 150 × 188, padding 4, seven rows of 24 with 2 px gaps: 2 × 4 + 7 × 24 + 6 × 2 = 188, so no row overflows.
- Label column 46 px, gap 6, control 90 px; "Range" (Main 12) is narrower than "Spacing", which already fits.
- The Range field's longest text "48 st" fits the 90 px field with the 4 px text inset.
- Minimum window size changes nothing: the popup has a fixed size and opens where it has room.

## 3. Docs and final checks

- [x] `res/manual/mix.md`: the Expert line's Detune clause reads "Detune from 0 to 100 %, default 20 %, the outermost copies' share of Range, with most of the control's travel on the low percentages; Range from 1 to 48 semitones, default 1"; the Beginner sentence listing the popup's rows adds Range after Detune.
- [x] `docs/plugin-vision.md` §4.2 "Matrix": add "Detune is a percentage of a per-cell Range of 1 to 48 semitones, default 1, on a square-law control as Serum 2 and Vital use (developer, 2026-12-06); *rejected:* detune in cents and a dropdown of fixed ranges."
- [x] `docs/glossary.md`: add "### Unison range" — "*(settled 2026-12-06)* — How many semitones a unison cell's full Detune reaches, 1 to 48, default 1; `MixConfigs::unisonRangeID`."
- [x] Human docs: one sentence each in `DomainStateEditableParameter.md` (skew added for the detune control), `MixConfigs.md` (Range entry), `UnisonPopupComponent.md` (seven rows).
- [x] Run `python scripts/run_unit_tests.py --filter LayoutLintTests` behind the banner; it passes.
- [x] Run `python scripts/run_screenshot_tests.py` behind the banner (shared with t7 and t8); the popup is closed in every key, and the screenshots are checked against `docs/design-standard.md`.
- [x] Run `python scripts/run_null_tests.py` behind the banner; the unison cases still match, since Range 1 keeps every detune.
- [x] Commit `docs: unison Range and percent Detune`.
