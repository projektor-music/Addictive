# u6 — Randomization for the Overtone generator

Plan 6 of the set u1..u8, run in order u1 → u8.

## Status

- Finished: chapters 1–5 done (898844f, 851cb38, e82251f, 3c8209e, and 7fbe3bb for u4's comment).
- Drift: the tests and `OvertoneRandomizer` were built together, so the red step was never run apart; the suite passed on its first build.
- Drift: `check_comments.py` flagged u4's "Chapters outline too" comment as a citation, reworded in 7fbe3bb.
- Drift: the full test link hit LNK1140 on a 6.3 GB test PDB, cleared by deleting it as `docs/lessons.md` (2026-10-17) says.

## Decisions

- A generator's Randomize and Vary move its harmonics, its inserts and the locked card's Phase, Phase Randomization and Harmonic Count (developer, 2026-12-06); *rejected:* also filling the chain with new effect types, harmonics only, and R3 padlocks now.
- Harmonics means each harmonic's level and phase; the ratios stay, with pitch, scale, the output section and the chain's layout (which effect sits where, its targets, bypass and Phase Cycles).
- Inserts means every occupied block's depths, its effect's parameters, its menu options and, for a Remap, its curve.
- Randomize draws levels on a random slope, 1/n raised to 0.5..2, each harmonic above the first jittered down to a quarter of its slope and silenced at a per-roll chance up to one half, so a roll reads as a tone rather than noise (vision §11 R5's per-component override).
- Vary moves a level in proportion to itself so a silent harmonic stays silent, wraps a phase, nudges every other value by up to its amount of travel, and keeps the options, as the effects' Vary keeps mode and option.
- The folder sits in the generator header's preset menu and in its header right-click menu, the two places the effects already use (settled for effects 2026-12-06).
- Random Preset loads from the generators' shared Overtone folder.
- The menu, the Vary amounts, the preset pick and the curve draw move into shared classes, so effects, generators and modulators run one Randomization folder.
- `RandomizationTests` is the 61st unit-test file, inside the cap of 61.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Randomization/Randomization.h/.cpp` | new: shared ids, folder, preset pick, write and nudge |
| `src/Core/Curve/CurveRandomizer.h/.cpp` | new: draws and nudges a curve entry |
| `src/Generate/Overtone/OvertoneRandomizer.h/.cpp` | new: the generator's Randomize and Vary |
| `src/Effects/Canvas/EffectRandomizer.h/.cpp` | uses Randomization |
| `src/Effects/Canvas/EffectFaceComponent.cpp`, `EffectWindowContentComponent.cpp` | call `Randomization::folder()` |
| `src/PluginEditor.h/.cpp` | wires both generator menus |
| `src/Tests/UnitTests/RandomizationTests.cpp` | new: the 61st test file, inside the cap of 61 |
| `docs/structure.md`, `docs/glossary.md`, `docs/plugin-vision.md` | entries |
| `docs/human-documentation/src/...` | three new docs, one appended paragraph |
| `res/manual/overtone.md`, `res/manual/preset-browser.md` | one sentence each |

## 1. Shared pieces

One Randomization folder and one curve draw serve every component that rolls.

- [x] Create `src/Core/Randomization/Randomization.h`:

  ```cpp
  #pragma once

  #include <JuceHeader.h>

  #include <array>
  #include <optional>

  #include "Graphics/Components/Interactive/MenuNode.h"

  class PresetSession;
  class PresetTarget;

  //==============================================================================
  /** The Randomization folder every rolling component shows, and the small actions its leaves share. Message thread only. */
  class Randomization final
  {
  public:
      /** Nothing to construct: this type is a named scope for shared functions, not an object. */
      Randomization() = delete;

      /** The folder's leaf ids; a Vary leaf is varyIdPrefix followed by its percent. */
      static inline const juce::String randomizeId { "random.randomize" };
      static inline const juce::String varyIdPrefix { "random.vary." };
      static inline const juce::String randomPresetId { "random.preset" };

      /** Vary's amounts, in percent of a control's travel. */
      static constexpr std::array<int, 3> varyPercents { 10, 25, 50 };

      /** Whether a folder offers Random Preset at all, and if so whether its folder holds a preset. */
      enum class Presets { None, Empty, Available };

      /** "Randomization": Randomize, a "Vary" folder of varyPercents, and Random Preset unless `presets` is None, enabled only when Available; every leaf keeps the menu open. */
      [[nodiscard]] static MenuNode folder(Presets presets);

      /** A Vary leaf's amount, 0..1, or nullopt for any other id. */
      [[nodiscard]] static std::optional<float> varyAmountOf(const juce::String& id);

      /** Whether `folderPath` under PresetLibrary::userRoot() lists any preset. */
      [[nodiscard]] static bool hasPresets(const juce::String& folderPath);

      /** Loads a random preset of `target`'s folder through `session` under `sessionKey`; false when the folder is empty. */
      static bool loadRandomPreset(PresetTarget& target, PresetSession& session, const juce::String& sessionKey, juce::Random& random);

      /** Writes `normalised`, clamped to 0..1, to `parameter` as one host gesture. */
      static void write(juce::RangedAudioParameter& parameter, float normalised);

      /** `value` moved by up to `amount` either way, drawn from `random`. */
      [[nodiscard]] static float nudge(float value, float amount, juce::Random& random);
  };
  ```

- [x] `Randomization.cpp` moves `EffectRandomizer::folder()`'s body into `folder()` (the Random Preset leaf added for `Empty` and `Available`, enabled for `Available`), moves the `write()` helper out of `EffectRandomizer.cpp`'s anonymous namespace, builds `loadRandomPreset()` from `EffectRandomizer::loadRandomPreset()`'s body with the target, session and key as parameters, and returns `value + amount * (2.0f * random.nextFloat() - 1.0f)` from `nudge()`.
- [x] `EffectRandomizer.h/.cpp`: the three ids, `varyPercents` and `folder()` go; `perform()` matches `Randomization::randomizeId`, `Randomization::varyAmountOf(id)` and `Randomization::randomPresetId`; `vary()` writes `Randomization::write(*parameter, Randomization::nudge(parameter->getValue(), amount, random))`; `loadRandomPreset()` builds its `EffectPresetTarget` and calls `Randomization::loadRandomPreset(target, *context.presetSession, PresetSession::effectKey(slot), random)`; `hasPresets()` calls `Randomization::hasPresets()` with its folder path.
- [x] `EffectFaceComponent.cpp` line 298 and `EffectWindowContentComponent.cpp` line 44 build `Randomization::folder(EffectRandomizer::hasPresets(slot) ? Randomization::Presets::Available : Randomization::Presets::Empty)`.
- [x] Create `src/Core/Curve/CurveRandomizer.h`:

  ```cpp
  #pragma once

  #include <JuceHeader.h>

  #include "Core/Parameters/DomainStateRegistry.h"

  //==============================================================================
  /** Draws and nudges the drawable curve held in a curve entry, for every Randomize and Vary that owns a curve. Message thread only. */
  class CurveRandomizer final
  {
  public:
      /** Nothing to construct: this type is a named scope for shared functions, not an object. */
      CurveRandomizer() = delete;

      /** The fewest and most points a drawn curve holds, endpoints included, the most also capped by its entry. */
      static constexpr int fewestPoints = 2, mostPoints = 8;

      /** Replaces the curve in `handle` with fewestPoints..mostPoints points at random positions and values, each segment at a random bend. */
      static void randomize(DomainStateRegistry& domainState, DomainStateRegistry::Handle handle, juce::Random& random);

      /** Moves every point of the curve in `handle` and every bend by up to `amount`, 0..1, either way, clamped as DrawableCurve clamps. */
      static void vary(DomainStateRegistry& domainState, DomainStateRegistry::Handle handle, float amount, juce::Random& random);
  };
  ```

- [x] `randomize()` reads a `DrawableCurve` from the entry (which sets its capacity), removes every interior point, moves point 0 to `(0, u)` and point 1 to `(1, u)`, adds `count - 2` points at `(u, u)` where `count` is drawn from `fewestPoints..juce::jmin(mostPoints, curve.getCapacity())`, sets every segment's shape to `u`, and writes it back; `u` is a fresh `random.nextFloat()` each time.
- [x] `vary()` reads the curve, moves each point to `(x + nudge, y + nudge)` with `movePoint()`, sets each segment's shape to its shape plus a nudge, and writes it back.
- [x] Not testable here: chapter 2 tests the curve draw.
- [x] Commit `refactor(random): one Randomization folder and a shared curve draw`.

## 2. Tests first

Which of a generator's values a roll may write is fixed by the developer's choice, not by the code (testing rule 1, registry and config lookups: which registry values a roll writes).

- [x] Create `src/Tests/UnitTests/RandomizationTests.cpp`, `class RandomizationTests : public juce::UnitTest` in category `"Core"`, registered by `static RandomizationTests randomizationTests;`.
- [x] `beginTest("Randomize moves a generator's harmonics, locked card and inserts and nothing else of it")`: build an `AddictiveAudioProcessor`, place a Remap in block 0 with `HarmonicChainState(domainState, registry, 0).place(0, (int) HarmonicInsertTypeInfo::Type::Remap)`, snapshot every parameter in `getParameterIds(oscillatorScope(0))` and every element and lane of the ratio, occupant, order, target-enable, bypass, phase-cycles, mute and five scale entries, run `OvertoneRandomizer::randomize(0, …)` with `juce::Random(1)`, and expect every snapshot unchanged except the three locked-card parameters and block 0's depth and parameter IDs.
- [x] In the same test, expect harmonic 1's level to be 1, every level within 0..1, and at least one level to differ from its default.
- [x] `beginTest("Vary keeps a silent harmonic silent and every value within its amount")`: set harmonic 5's level to 0, snapshot the locked card's three parameters, run `OvertoneRandomizer::vary(0, 0.1f, …)`, and expect harmonic 5 at 0 and each of the three within 0.1 normalised of before.
- [x] `beginTest("a drawn curve keeps its endpoints and holds two to eight points")`: run `CurveRandomizer::randomize()` on `generatorEntryID(0, insertCurveID(0))` with ten seeds, read each into a `DrawableCurve`, and expect point 0 at x 0, the last at x 1, and a count within 2..8.
- [x] Run `python scripts/run_unit_tests.py --filter Randomization` behind the banner; it fails to compile until chapter 3, which is the red step.

## 3. OvertoneRandomizer

- [x] Create `src/Generate/Overtone/OvertoneRandomizer.h`:

  ```cpp
  #pragma once

  #include <JuceHeader.h>

  #include "Core/Parameters/DomainStateRegistry.h"
  #include "Core/Parameters/ParameterRegistry.h"

  //==============================================================================
  /** The Randomization folder's Randomize and Vary on one Overtone generator: its harmonics, its locked card and its occupied inserts. Message thread only. */
  class OvertoneRandomizer final
  {
  public:
      /** Nothing to construct: this type is a named scope for shared functions, not an object. */
      OvertoneRandomizer() = delete;

      /** The shallowest and steepest spectral slope Randomize draws, as the power 1/n is raised to; 1 is a saw. */
      static constexpr float slopeMin = 0.5f, slopeMax = 2.0f;

      /** How far below its slope a drawn harmonic may land, as the lowest fraction of it. */
      static constexpr float jitterFloor = 0.25f;

      /** The highest per-roll chance of silencing each harmonic above the first. */
      static constexpr float gapChanceMax = 0.5f;

      /** Draws harmonic levels and phases, the locked card's Phase, Phase Randomization and Harmonic Count, and every occupied block's depths, parameters, options and Remap curve; pitch, scale, output, ratios and the chain's layout stay. */
      static void randomize(int generator, ParameterRegistry& parameters, DomainStateRegistry& domainState, juce::Random& random);

      /** Moves what randomize() draws by up to `amount`, 0..1: a level in proportion to itself, a phase wrapping, the options staying. */
      static void vary(int generator, float amount, ParameterRegistry& parameters, DomainStateRegistry& domainState, juce::Random& random);

      /** Runs Randomize or a Vary leaf on `generator`, returning false for any other id, Random Preset included. */
      static bool perform(const juce::String& id, int generator, ParameterRegistry& parameters, DomainStateRegistry& domainState,
                          juce::Random& random);
  };
  ```

- [x] `randomize()`, harmonics: `slope = juce::jmap(u, slopeMin, slopeMax)` and `gapChance = u * gapChanceMax` once per roll; for harmonic `n` (0-based) the level is 1 for `n == 0`, else `std::pow((float) (n + 1), -slope) * juce::jmap(u, jitterFloor, 1.0f)`, set to 0 when `u < gapChance`; the phase is `u`; both written to `generatorEntryID(generator, harmonicVolumeID)` and `harmonicPhaseID` across `Constants::harmonicAmount`.
- [x] `randomize()`, locked card: `Randomization::write()` of a fresh `u` to `generatorID(generator, basicsPhaseID)`, `basicsRandomizeID` and `basicsCountID`.
- [x] `randomize()`, inserts: with `HarmonicChainState chain(domainState, parameters, generator)`, for each block whose `chain.getOccupant(block)` is in the library, `describe()` its type; write `u` to `insertParamID(generator, block, index)` for each of `description.parameters`, and to the volume, phase and ratio depth IDs its `targets` reach.
- [x] Options: when `description.optionChoices` is set, lane 0 takes a random entry of `optionChoices(0, 0)` and lane 1 a random entry of `optionChoices(1, lane0)` when that is not empty, each through `chain.setOption()`.
- [x] Curve: a Remap block also runs `CurveRandomizer::randomize()` on `generatorEntryID(generator, insertCurveID(block))`.
- [x] `vary()`: a level becomes `juce::jlimit(0.0f, 1.0f, level * (1.0f + Randomization::nudge(0.0f, amount, random)))`, a phase becomes `phase + nudge` wrapped into 0..1 as `p - std::floor(p)`, every parameter `randomize()` writes is written as its value nudged, and a Remap's curve runs `CurveRandomizer::vary()`.
- [x] `perform()` runs `randomize()` for `Randomization::randomizeId` and `vary()` for a `varyAmountOf()` hit.
- [x] Run `python scripts/run_unit_tests.py --filter Randomization` behind the banner; it passes.
- [x] Commit `feat(generate): Randomize and Vary for the Overtone generator`.

## 4. The menus

- [x] `PluginEditor.h` gains `juce::Random random;` and `void randomizeGenerator(int generator, const juce::String& id);` documented "Runs Randomization leaf `id` on generator `generator`, Random Preset through its own preset target."
- [x] `randomizeGenerator()` calls `Randomization::loadRandomPreset(*overtonePresetTargets[(size_t) generator], audioProcessor.getPresetSession(), PresetSession::generatorKey(generator), random)` for `randomPresetId`, else `OvertoneRandomizer::perform(id, generator, audioProcessor.getParameterRegistry(), audioProcessor.getDomainStateRegistry(), random)`.
- [x] In the per-generator loop beside the copy-paste wiring, a `folder` lambda returns `Randomization::folder(Randomization::hasPresets("Overtone") ? Randomization::Presets::Available : Randomization::Presets::Empty)`, passed to `getPresetBrowser()->setExtraFolder(folder, chosen)` and to `copyPasteMenu.extraNodes` as a one-node vector, with `chosen` calling `randomizeGenerator(generator, id)` for both.
- [x] Not testable: menu wiring (testing rule 2).
- [x] Commit `feat(generate): the Randomization folder in a generator's menus`.

## Layout spec

- No new layout: the folder is one more row in two existing menus, the preset menu after Show in Folder and the right-click menu after the three clipboard rows, at those menus' row height, font and width.
- Every rule in `docs/design-standard.md` was checked: the menus open below their header as before, and "Randomization" and "Random Preset" fit the menus' width unelided.

## 5. Docs and checks

- [x] `docs/structure.md`: add `Core/Randomization/Randomization` ("The Randomization folder and the actions its leaves share across effects, generators and modulators"), `Core/Curve/CurveRandomizer` ("Draws and nudges a curve entry for any Randomize or Vary"), `Generate/Overtone/OvertoneRandomizer` ("A generator's Randomize and Vary: harmonics, the locked card and occupied inserts") and `Tests/UnitTests/RandomizationTests`.
- [x] `docs/glossary.md` "Randomization": its status becomes "*(randomization, built for effects and generators 2026-12-06)*".
- [x] `docs/plugin-vision.md` §11 status line: add "Generators followed the same day, moving harmonic levels and phases, the locked card and the occupied inserts (developer); *rejected:* filling the chain, harmonics only, and R3 padlocks now."
- [x] `res/manual/overtone.md`, the chapter's Beginner band: add "The header's preset menu and its right-click menu hold Randomization, which rolls the harmonics, the locked card and the effects in the chain while pitch and output stay put."
- [x] `res/manual/preset-browser.md`: after the effect window sentence add "A generator's menu holds the same folder."
- [x] New human docs, each one paragraph of design reasoning: `docs/human-documentation/src/Core/Randomization/Randomization.md`, `docs/human-documentation/src/Core/Curve/CurveRandomizer.md`, `docs/human-documentation/src/Generate/Overtone/OvertoneRandomizer.md`.
- [x] Append to `docs/human-documentation/src/Effects/Canvas/EffectRandomizer.md`: "Since 2026-12-06 the folder, the Vary amounts and the preset pick live in Randomization, shared with generators and modulators."
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both report 0.
- [x] Run `python scripts/run_unit_tests.py` behind the banner; every suite passes.
- [x] Commit `docs: generator randomization`.
