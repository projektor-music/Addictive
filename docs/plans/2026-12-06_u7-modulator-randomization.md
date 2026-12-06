# u7 — Randomization for every modulator card

Plan 7 of the set u1..u8, run in order u1 → u8.

## Status

- Finished: chapters 1–4 done (1450ca2, 64c3396, 0ae0a73).
- Drift: the tests and `ModulatorRandomizer` were built together, so the red step was the missing class rather than a separate run.

## Decisions

- Every card type rolls: LFOs, envelopes, the Amp Env and the Mod Wheels (developer, 2026-12-06); *rejected:* holding the Amp Env's sustain, and LFOs and envelopes only.
- An LFO rolls its rate, its sync division and its curve; its trigger, timebase, grid and snap stay.
- An envelope, the Amp Env included, rolls all eight of its parameters: five stages and three tensions.
- A Mod Wheel rolls its remap curve, never the wheel's position.
- Vary nudges the same values and keeps an LFO's division, as the effects' Vary keeps its menus.
- The folder sits in each card's header right-click menu, after the clipboard rows where a card has them; the Amp Env and the Mod Wheels, which cannot be copied, get a right-click menu holding only the folder.
- Cards have no presets of their own, so their folder has no Random Preset.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/ModulatorRandomizer.h/.cpp` | new |
| `src/Graphics/Components/Interactive/CopyPasteMenu.h/.cpp` | `showsClipboard` |
| `src/Modulation/ModulatorRackComponent.h/.cpp` | one card menu for every card |
| `src/PluginEditor.h/.cpp` | the Amp Env's menu |
| `src/Tests/UnitTests/RandomizationTests.cpp` | two tests |
| `docs/structure.md`, `docs/glossary.md`, `docs/plugin-vision.md`, `res/manual/modulation.md` | entries |
| `docs/human-documentation/src/Modulation/ModulatorRandomizer.md` | new |

## 1. Tests first

Which of a card's values a roll may write is the developer's choice (testing rule 1, registry and config lookups).

- [x] `RandomizationTests` gains `beginTest("Randomize on an LFO never moves its trigger, timebase, grid or snap")`: snapshot LFO 1's `lfoTriggerID(0)`, `lfoTimebaseID(0)`, `lfoGridXID(0)`, `lfoGridYID(0)` and `lfoSnapID(0)` entries, run `ModulatorRandomizer::randomize(ModulationSourceId::Lfo1, …)` with `juce::Random(1)`, expect all five unchanged and the rate or the curve to differ.
- [x] `beginTest("Vary keeps every Amp Env parameter within its amount")`: snapshot the eight `AhdsrBinding::ampEnvelope().parameterIds` values, run `ModulatorRandomizer::vary(ModulationSourceId::AmpEnv, 0.1f, …)`, and expect each within 0.1 normalised of before.
- [x] Run `python scripts/run_unit_tests.py --filter Randomization` behind the banner; it fails to compile until chapter 2, which is the red step.

## 2. ModulatorRandomizer

- [x] Create `src/Modulation/ModulatorRandomizer.h`:

  ```cpp
  #pragma once

  #include <JuceHeader.h>

  #include "Core/Parameters/DomainStateRegistry.h"
  #include "Core/Parameters/ParameterRegistry.h"
  #include "Modulation/ModulationTargets.h"

  //==============================================================================
  /** The Randomization folder's Randomize and Vary on one modulator card. Message thread only. */
  class ModulatorRandomizer final
  {
  public:
      /** Nothing to construct: this type is a named scope for shared functions, not an object. */
      ModulatorRandomizer() = delete;

      /** Draws an LFO's rate, division and curve, an envelope's eight parameters (the Amp Env's included), or a Mod Wheel's curve; trigger, timebase, grid, snap and the wheel's position stay. */
      static void randomize(ModulationSourceId source, ParameterRegistry& parameters, DomainStateRegistry& domainState, juce::Random& random);

      /** Moves what randomize() draws by up to `amount`, 0..1, of its travel, an LFO's division staying. */
      static void vary(ModulationSourceId source, float amount, ParameterRegistry& parameters, DomainStateRegistry& domainState,
                       juce::Random& random);

      /** Runs Randomize or a Vary leaf on `source`, returning false for any other id. */
      static bool perform(const juce::String& id, ModulationSourceId source, ParameterRegistry& parameters,
                          DomainStateRegistry& domainState, juce::Random& random);
  };
  ```

- [x] `randomize()`: for `lfoInstanceOf(source) >= 0`, `Randomization::write()` a fresh `u` to `lfoRateID(lfo)`, set `lfoDivisionID(lfo)` element 0 to `random.nextInt((int) DomainStateConfigs::lfo1DivisionMax + 1)`, and run `CurveRandomizer::randomize()` on `lfoCurveID(lfo)`.
- [x] For an envelope instance or `AmpEnv`, write a fresh `u` to every id of `AhdsrBinding::envelope(instance)` or `AhdsrBinding::ampEnvelope()`.
- [x] For `modWheelInstanceOf(source) >= 0`, run `CurveRandomizer::randomize()` on `modWheelCurveID(wheel)`.
- [x] `vary()` nudges the same parameters with `Randomization::nudge()` and runs `CurveRandomizer::vary()` on the same curves.
- [x] `perform()` runs `randomize()` for `Randomization::randomizeId` and `vary()` for a `varyAmountOf()` hit.
- [x] Run `python scripts/run_unit_tests.py --filter Randomization` behind the banner; it passes.
- [x] Commit `feat(modulation): Randomize and Vary for modulator cards`.

## 3. The menus

- [x] `CopyPasteMenu.h` gains `/** Whether Copy, Paste and Paste with modulation lead the menu; a card with nothing to copy clears it to show only its extras. */ bool showsClipboard = true;`, and `toggleFor()` starts `entries` empty when it is false.
- [x] `ModulatorRackComponent`: `openCopyPasteMenu` becomes `void openCardMenu(ModulationSourceId source, juce::Component& header);` documented "Opens `source`'s right-click menu under `header`: the clipboard rows for an LFO or an envelope, then the Randomization folder."
- [x] `openCardMenu()` sets `copyPasteMenu.showsClipboard` to whether `source` is an LFO or an envelope, wires the clipboard callbacks only then, sets `extraNodes` to `{ Randomization::folder(Randomization::Presets::None) }` and `onExtraChosen` to `ModulatorRandomizer::perform(id, source, registry, domainState, random)`.
- [x] The rack gains a private `juce::Random random;`, and `makeCard()` sets `onContextClick` on every card's header.
- [x] `PluginEditor.h` gains `CopyPasteMenu ampEnvMenu;` ("The Amp Env card's right-click menu, which holds only the Randomization folder."), and the constructor, after building `ahdsrCard`, clears its `showsClipboard`, sets its extras to the same folder and `ModulatorRandomizer::perform(id, ModulationSourceId::AmpEnv, …, random)`, and sets the card header's `onContextClick` to toggle it under the header.
- [x] Not testable: menu wiring (testing rule 2).
- [x] Commit `feat(modulation): the Randomization folder on every card's right-click menu`.

## Layout spec

- No new layout: the folder is a row in the card menus, which open below the header as before, at the card menu's row height, font and width; the Amp Env and Mod Wheel menus hold that one row.
- Every rule in `docs/design-standard.md` was checked: the menus open below their header with room, and "Randomization" fits unelided.

## 4. Docs and checks

- [x] `docs/structure.md`: add `Modulation/ModulatorRandomizer` ("A modulator card's Randomize and Vary: rate, division, stages and curves").
- [x] `docs/glossary.md` "Randomization": its status becomes "*(randomization, built for effects, generators and modulator cards 2026-12-06)*".
- [x] `docs/plugin-vision.md` §11 status line: add "Every modulator card followed, the Amp Env fully, from each card's right-click menu (developer); *rejected:* holding the Amp Env's sustain, and LFOs and envelopes only."
- [x] `res/manual/modulation.md`, the chapter's Beginner band: add "Right-click a card's header for Randomization, which rolls its rate, stages or curve while its trigger, timebase and grid stay."
- [x] New human doc `docs/human-documentation/src/Modulation/ModulatorRandomizer.md`, one paragraph of design reasoning.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both report 0.
- [x] Run `python scripts/run_unit_tests.py` behind the banner; every suite passes.
- [x] Commit `docs: modulator card randomization`.
