# fxr-4 — Filter slopes 6, 18, 36 and 48 dB

The developer asked for 6, 18, 36 and 48 dB slopes on the Filter's Low Pass and High Pass (2026-10-18 effects-testing notes).

## Status

- **Finished** 2026-10-18; fxr-5 is active.
- Last completed: chapter 3; the effects null baselines are still unapproved, so `fx_filter` reports NEW rather than passing.
- Next: none.
- Drift: the slope test reads 800/1600 Hz and 625/1250 Hz instead of 1600/3200 and 312.5/625, because 48 dB five octaves out hits the display's -240 dB floor.

## Settled decisions

- Only Low Pass and High Pass get the new slopes (developer, 2026-10-18); Band Pass, Notch and Peak keep 12 and 24 dB.
- The new `FilterSlope` values are appended after `Slope24`, so a saved patch keeps its numbers; the menu lists slopes shallowest first.
- A stored slope a type does not offer runs as the nearest one it does, 12 dB for 6 and 24 dB for 18, 36 and 48, and the menu shows that one; the stored value is not rewritten.
- 6 and 18 dB add a first-order `OnePoleTpt` ahead of the SVF stages; 12, 24, 36 and 48 dB cascade one to four SVF stages with Butterworth Qs.
- Resonance rides on the highest-Q stage, so it has no effect at 6 dB, where there is no SVF stage.
- The 24 dB Qs stay exactly 0.5412 and 1.3066, so the existing 24 dB sound and its null baseline do not move.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Parameters/EffectConfigs.h` | Four new `FilterSlope` values |
| `src/Effects/Dsp/OnePoleTpt.h/.cpp` | A static complex `response()` |
| `src/Effects/Filter/FilterEffect.h/.cpp` | Slope tables, the pole, up to four stages |
| `src/Effects/Filter/FilterVisualizerComponent.cpp` | The effective slope |
| `src/Effects/Filter/FilterEditorComponent.h/.cpp` | Slope menu per type |
| `src/Effects/Canvas/EffectUi.cpp` | Filter option labels per type |
| `src/Tests/UnitTests/EffectsDspTests.cpp` | Slope and fallback tests |
| `res/manual/filter.md` | Slope text |
| `docs/human-documentation/src/...` | Appends |

## 1. The slopes in the DSP

- [x] Write the tests first, in `EffectsDspTests.cpp` (rule 1: DSP math):
  - `beginTest("Each Low Pass and High Pass slope falls by its order per octave")`: for every slope in `FilterEffect::slopesFor(FilterType::LowPass)`, `displayResponseDb(LowPass, slope, 100.0, 0.0f, 0.0f, 0.0f, 100.0f, 48000.0, hz)` at 3200 Hz minus at 1600 Hz is within 1.5 dB of `-slopeDb(slope)`; for High Pass at a 10000 Hz cutoff, 625 Hz minus 312.5 Hz is within 1.5 dB of `+slopeDb(slope)`.
  - `beginTest("A type runs the nearest slope it offers")`: `effectiveSlope(BandPass, Slope6) == Slope12`, `effectiveSlope(Notch, Slope18) == Slope24`, `effectiveSlope(Peak, Slope48) == Slope24`, `effectiveSlope(LowPass, Slope36) == Slope36`, `effectiveSlope(HighPass, Slope6) == Slope6`.
- [x] In `EffectConfigs.h`, change the enum to `enum class FilterSlope : int { Slope12, Slope24, Slope6, Slope18, Slope36, Slope48 };` and its comment to "/** The filter's frozen slope numbers, stored in its option; new slopes are appended so a saved patch keeps its numbers. */".
- [x] In `OnePoleTpt.h`, include `<complex>` and declare, above `magnitudeDb`:
  ```cpp
  /** The exact digital complex response of the low pass (or the high pass) at `hz`; magnitudeDb() is its magnitude in dB. */
  [[nodiscard]] static std::complex<double> response(bool highPass, double cutoffHz, double sampleRate, double hz) noexcept;
  ```
  Move `magnitudeDb`'s body into it, returning `h`, and make `magnitudeDb` return `20.0 * std::log10(juce::jmax(1.0e-12, std::abs(response(highPass, cutoffHz, sampleRate, hz))))`.
- [x] In `FilterEffect.h`, add the public declarations, replacing the inline `stageCount`:
  ```cpp
  /** The most SVF stages a slope runs. */
  static constexpr int maxStages = 4;

  /** The slopes `type` offers, shallowest first: all six for Low Pass and High Pass, 12 and 24 dB for the rest. */
  [[nodiscard]] static std::vector<FilterSlope> slopesFor(FilterType type);

  /** The slope `type` runs for a stored `slope`: itself when offered, else 12 dB for 6 dB and 24 dB for 18, 36 and 48. */
  [[nodiscard]] static FilterSlope effectiveSlope(FilterType type, FilterSlope slope) noexcept;

  /** The slope's dB per octave: 6, 12, 18, 24, 36 or 48. */
  [[nodiscard]] static int slopeDb(FilterSlope slope) noexcept;

  /** How many SVF stages `slope` runs: none at 6 dB, one at 12 and 18, two at 24, three at 36, four at 48. */
  [[nodiscard]] static int stageCount(FilterSlope slope) noexcept;

  /** Whether `slope` runs a first-order pole ahead of its stages: 6 and 18 dB. */
  [[nodiscard]] static bool usesPole(FilterSlope slope) noexcept;
  ```
  and include `<vector>`.
- [x] Change `stageSetup`'s comment to "/** The response and Q of SVF stage `stage` (0 .. stageCount(slope) - 1) for `type`, an effective `slope` and resonance 0..100. */".
- [x] Change `displayResponseDb`'s comment to "/** The level, in dB, of the dry/wet blend at `hz`: (1 - mix) + mix x displayDriveGain(driveDb) x the pole's and every stage's response; what the Visualizer draws. */".
- [x] In `FilterEffect.cpp`, replace `fourthOrderQ` with:
  ```cpp
  /** Butterworth stage Qs for 12, 24, 36 and 48 dB, lowest first; the 24 dB pair keeps the values the filter shipped with. */
  constexpr double butterworthQs[FilterEffect::maxStages][FilterEffect::maxStages] {
      { 0.7071 },
      { 0.5412, 1.3066 },
      { 0.51764, 0.70711, 1.93185 },
      { 0.50980, 0.60134, 0.89998, 2.56292 }
  };

  /** The SVF stage of a third-order Butterworth, after its pole. */
  constexpr double thirdOrderQ = 1.0;
  ```
- [x] Implement `slopesFor`, `effectiveSlope`, `slopeDb`, `stageCount` and `usesPole` as their comments say, and `stageSetup` as: Low Pass and High Pass take `thirdOrderQ` at 18 dB and `butterworthQs[stageCount - 1][stage]` otherwise, adding `resonanceTerm(resonance)` on the last stage only; Band Pass at 24 dB takes the 24 dB row the same way; every other case takes `butterworthQ + resonanceTerm(resonance)`.
- [x] In `displayResponseDb`, multiply `wet` by `OnePoleTpt::response(type == FilterType::HighPass, cutoffHz, sampleRate, hz)` when `usesPole(slope)`, before the stages.
- [x] In `FilterEffect.h`, change `stages` to `std::array<std::array<SvfCore, maxStages>, 2>` with the comment "/** [channel][stage]. */", add `/** The 6 and 18 dB slopes' first-order stage, per channel. */ std::array<OnePoleTpt, 2> poles;`, and include `Effects/Dsp/OnePoleTpt.h`.
- [x] In `processEffect`, read `const auto slope = effectiveSlope(type, (FilterSlope) juce::jlimit(0, (int) FilterSlope::Slope48, option()));`, size `setups` to `maxStages` filled for `stage < count`, set the pole up with `poles[channel].setup(cutoff, sampleRate)` in the same coefficient step, and run the pole's low or high pass on `wet` before the stages when `usesPole(slope)`.
- [x] In `prepareEffect`, reset both poles beside the stages.
- [x] Change the class comment to "/** The clean Filter effect: up to four SVF stages per channel, with a one-pole stage ahead of them at 6 and 18 dB, drive before them, mix and output after. */".
- [x] Run `python scripts/run_unit_tests.py`; the two new tests pass.
- [x] Commit: `feat(effects): the filter's Low Pass and High Pass gain 6, 18, 36 and 48 dB slopes`.

## 2. The slope menu and the curve

- [x] In `FilterVisualizerComponent::paintVisualization`, read the slope as `FilterEffect::effectiveSlope(type, (FilterSlope) juce::jlimit(0, (int) FilterSlope::Slope48, context.patch.getOption(slot)))`.
- [x] In `EffectUi::optionLabels`, make the Filter case return `juce::String(FilterEffect::slopeDb(slope)) + " dB"` for each slope of `FilterEffect::slopesFor((FilterType) juce::jlimit(0, (int) FilterType::Peak, mode))`, including `Effects/Filter/FilterEffect.h`.
- [x] In `FilterEditorComponent.cpp`, add to the anonymous namespace:
  ```cpp
  /** `type`'s slopes as menu nodes, each id its frozen FilterSlope number and each label its dB per octave. */
  std::vector<MenuNode> slopeNodes(FilterType type);
  ```
  using `FilterEffect::slopesFor` and the labels from `EffectUi::optionLabels(EffectType::Filter, (int) type)`.
- [x] Build `slopeMenu` from `slopeNodes` of the current type, selected on the effective slope's id.
- [x] In `refreshMenusFromState`, call `slopeMenu->setNodes(slopeNodes(type))` and select `juce::String((int) FilterEffect::effectiveSlope(type, stored))`, and change its comment in the .h to "/** The menus show what the patch holds, the slope menu listing only what the type offers. */".
- [x] Commit: `feat(effects): the filter's slope menu lists what each type offers`.

## 3. Docs and verification

- [x] In `res/manual/filter.md`, replace the Slope Beginner line with "How steeply the filter cuts beyond the cutoff: 6 to 48 dB per octave for Low Pass and High Pass, 12 or 24 for the others." and its Expert line with "Every 12 dB adds a stage in series and 6 and 18 dB add a gentler one ahead of them; resonance rides on the sharpest stage, so it does nothing at 6 dB."
- [x] Append one dated sentence each to the human docs of `Effects/Filter/FilterEffect`, `Effects/Filter/FilterEditorComponent`, `Effects/Dsp/OnePoleTpt` and `Core/Parameters/EffectConfigs`, naming the change and "(TODO 2026-10-18)"; the `EffectConfigs` one records that the new slopes are appended to keep saved numbers.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both report TOTAL 0.
- [x] Run `python scripts/run_null_tests.py`; `fx_filter` must still pass, because 12 and 24 dB are unchanged.
- [x] Run `python scripts/run_screenshot_tests.py --details` once; approve each changed key after checking that only the filter moved.
- [x] Commit: `docs(effects): filter slope manual and design notes; fxr-4 finished`, with this plan ticked, Status set to finished, and fxr-5 activated.
