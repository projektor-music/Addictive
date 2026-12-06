# u5 — Up to four Mod Wheel modulators

Plan 5 of the set u1..u8, run in order u1 → u8.

## Status

- Finished: chapters 1–4 done (763c7ef, 97eb43c, 18c8c44).
- Drift: the null run's one difference is the psytrance bass, unchanged at 0.0414 since t3's distortion rework.

## Decisions

- A patch holds up to four Mod Wheel cards (developer, 2026-12-06); *rejected for now:* the one Mod Wheel of 2026-10-31.
- Every Mod Wheel card reads the keyboard strip's one wheel through its own remap curve, so one wheel gesture can drive targets along different curves; the strip keeps one wheel.
- The cards are named "Mod Wheel 1" to "Mod Wheel 4", numbered like the LFOs and envelopes.
- The first wheel keeps source id 3 and the entry `modWheelCurve`, so saved patches, assignments and null fixtures load unchanged; wheels 2 to 4 take the new source ids 19, 20 and 21.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Util/Constants.h` | `modWheelInstanceCap` |
| `src/Modulation/ModulationTargets.h` | three source ids, `modWheelSource()`, `modWheelInstanceOf()` |
| `src/Core/Parameters/DomainStateConfigs.h` | `modWheelCurveID(int)`, four curve entries, order capacity |
| `src/Modulation/ModWheel/ModWheelSource.h/.cpp` | an instance |
| `src/PluginProcessor.h/.cpp` | four sources |
| `src/Modulation/ModulatorRoster.cpp` | cap, add, names, reset, orphans |
| `src/Modulation/ModulationUiState.cpp` | four rows |
| `src/Modulation/ModWheel/ModWheelComponent.h/.cpp` | an instance and its title |
| `src/Modulation/ModulatorRackComponent.cpp` | passes the instance |
| `src/Tests/UnitTests/ModulationRouterTests.cpp`, `ModulationTargetsTests.cpp`, `DomainStateRegistryTests.cpp` | updated first |
| `res/manual/modulation.md`, `res/manual/mod-wheel.md`, `docs/plugin-vision.md`, `docs/glossary.md` | wording |

## 1. Tests first

The cap and the id mapping have right answers of their own (testing rule 1, registry and config lookups).

- [x] `ModulationRouterTests` (line 211): the single `add(ModWheel)` pair becomes a loop expecting `ModulationTargets::modWheelSource(0..3)` in turn, then `ModulationSourceId::None`.
- [x] `ModulationTargetsTests` gains `beginTest("each mod wheel instance maps to its source and back")`: for instances 0..3, `modWheelInstanceOf(modWheelSource(i)) == i`; `modWheelSource(0) == ModulationSourceId::ModWheel`; `modWheelInstanceOf(ModulationSourceId::Lfo1) == -1`.
- [x] `DomainStateRegistryTests`: `110` becomes `113`, line 81 resolves `modWheelCurveID(0)`, and it expects `modWheelCurveID(0) == "modWheelCurve"` and `modWheelCurveID(3)` to resolve.
- [x] `ModulationRouterTests` line 111 reads `modWheelCurveID(0)`.
- [x] They fail to compile until chapter 2, which is the red step.

## 2. The ids, entries and sources

- [x] `Constants.h` gains, beside `modulatorInstanceCap`, `static constexpr int modWheelInstanceCap = 4;` documented "How many Mod Wheel cards a patch may hold, each remapping the one wheel."
- [x] `ModulationSourceId` gains `ModWheel2 = 19, ModWheel3 = 20, ModWheel4 = 21` after `Env8`, and `sourceIdCount` becomes `(int) ModulationSourceId::ModWheel4 + 1`.
- [x] `ModulationTargets` gains, beside the LFO pair:

  ```cpp
  /** Mod Wheel `instance`'s source, 0-based; the first keeps the id saved patches hold. */
  [[nodiscard]] static constexpr ModulationSourceId modWheelSource(const int instance) noexcept
  {
      return instance == 0 ? ModulationSourceId::ModWheel : (ModulationSourceId) (18 + instance);
  }

  /** `source`'s 0-based Mod Wheel instance, or -1 for any other modulator. */
  [[nodiscard]] static constexpr int modWheelInstanceOf(const ModulationSourceId source) noexcept
  {
      if (source == ModulationSourceId::ModWheel)
          return 0;

      return source >= ModulationSourceId::ModWheel2 && source <= ModulationSourceId::ModWheel4 ? (int) source - 18 : -1;
  }
  ```

- [x] `DomainStateConfigs`: `static inline juce::String modWheelCurveID` becomes `static juce::String modWheelCurveID(const int instance)` returning `"modWheelCurve"` for instance 0 and `"modWheel" + juce::String(instance + 1) + "Curve"` otherwise, documented "Mod Wheel `instance`'s remap curve, 0-based; the first keeps its saved name."
- [x] Its one declaration becomes a loop over `Constants::modWheelInstanceCap` with the same kind, size, range and default, and `modulatorOrderCapacity` becomes `2 * Constants::modulatorInstanceCap + Constants::modWheelInstanceCap`.
- [x] `ModWheelSource(ParameterRegistry&, DomainStateRegistry&, int instance)` resolves `modWheelCurveID(instance)`; its doc gains "`instance` picks which card's curve the one wheel passes through."
- [x] `PluginProcessor.h`: `ModWheelSource modWheelSource;` becomes `std::array<std::unique_ptr<ModWheelSource>, Constants::modWheelInstanceCap> modWheelSources;`, built and registered in the constructor body's loop with `modulationRouter.addSource(ModulationTargets::modWheelSource(instance), *modWheelSources[(size_t) instance])`, and the initialiser-list entry goes.
- [x] Every other `DomainStateConfigs::modWheelCurveID` use passes the instance it means.
- [x] Commit `feat(modulation): four mod wheel sources and curve entries`.

## 3. The roster and the cards

- [x] `ModulatorRoster::canAdd` caps `Type::ModWheel` at `Constants::modWheelInstanceCap`.
- [x] `add()` searches the lowest free instance for every type, using `modWheelSource(instance)` for the wheel, over that type's own cap.
- [x] `dropOrphans()` clears every Mod Wheel instance not held, in the same loop shape as the LFOs.
- [x] `nameOf()` returns `"Mod Wheel " + juce::String(modWheelInstanceOf(source) + 1)` for a wheel.
- [x] `resetInstance()` resets `modWheelCurveID(modWheelInstanceOf(source))`.
- [x] `ModulationUiState`'s source table lists the four wheels in place of the one, each with `ModulatorAccent_ModWheel`.
- [x] `ModWheelComponent(ConfigKeys::ModWheelType key, int instance, ParameterRegistry&, DomainStateRegistry&, DomainStateWatcher&)` binds `modWheelCurveID(instance)`, calls `setTitle(ModulatorRoster::nameOf(ModulationTargets::modWheelSource(instance)))` and sets the same title on its header strip as `LfoComponent` does.
- [x] `ModulatorRackComponent::makeCard` passes `ModulationTargets::modWheelInstanceOf(source)`.
- [x] Run `python scripts/run_unit_tests.py` behind the banner; every suite passes.
- [x] Run `python scripts/run_null_tests.py tests/audio/overtone_tests.json` behind the banner; nothing differs, since wheel 1's id and entry stand.
- [x] Commit `feat(modulation): up to four Mod Wheel cards`.

## Layout spec

- A Mod Wheel card stays 204 × 204; its header reads "Mod Wheel 1" to "Mod Wheel 4" in the header's font, which fits the header strip unelided.
- The '+' menu's Mod Wheel row dims at four wheels, as the other types dim at eight.
- Every rule in `docs/design-standard.md` was checked; nothing else changes on screen.

## 4. Docs

- [x] `res/manual/modulation.md` line 23: "one Mod Wheel" becomes "four Mod Wheels".
- [x] `res/manual/mod-wheel.md`, the chapter's Beginner band: add "Up to four Mod Wheel cards can read the one wheel, each through its own curve, so a single wheel move can push different targets in different ways."
- [x] `docs/plugin-vision.md` §4.5 "Dynamic modulators": add "*Revised 2026-12-06:* up to four Mod Wheels, each remapping the one keyboard wheel through its own curve (developer); *rejected:* the single Mod Wheel."
- [x] `docs/glossary.md` "Mod wheel card": the line becomes "*(built 2026-10-03, up to four since 2026-12-06)* — An addable modulator card remapping the keyboard's one mod wheel through its own graph."
- [x] Commit `docs: four mod wheels`.
