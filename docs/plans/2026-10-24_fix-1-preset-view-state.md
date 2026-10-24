# Fix 1 — view state is saved but never marks a preset modified

First of four sequenced fix plans (fix-1 → fix-2 → fix-3 → fix-4) cut from the 2026-10-24 testing notes; this one is **finished**.

## Status

- **Last completed:** chapter 1 — plan finished.
- **Next:** nothing; fix-2 is active.
- **Drift:** none; validated against `1ea0c0a`.

## Settled decisions

- Panning or zooming the effects canvas must not mark a preset modified, though the preset still saves the view (developer, 2026-10-24).
- The same holds for effect face positions, the LFO grid X/Y and snap, the keyboard highlight key/scale/mode, and the pitch bend and mod wheel parameters (developer, 2026-10-24).
- The mechanism is a per-declaration `countsAsEdit` flag defaulting to true, so a new entry counts unless it says otherwise.
- Such values still save, load and reset with Init exactly as before; only `readOwnedValues()` skips them.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Parameters/DomainStateConfigs.h` | `EntryDeclaration::countsAsEdit`; six declarations flagged; effects conversion passes the flag |
| `src/Core/Parameters/EffectConfigs.h` | `EntrySpec::countsAsEdit`; `positionID` and `viewID` flagged |
| `src/Core/Parameters/DomainStateRegistry.h/.cpp` | `Entry::countsAsEdit`, copied in `build()`; `countsAsEdit(Handle)` accessor |
| `src/Core/Parameters/ParameterConfigs.h` | `static bool countsAsEdit(const juce::String&)` |
| `src/Core/Presets/PresetTarget.h` | `readOwnedValues()` doc |
| `src/Core/Presets/GlobalPresetTarget.cpp`, `src/Core/Presets/ScopePresetTarget.cpp` | skip values that do not count |
| `src/Tests/UnitTests/PresetLibraryTests.cpp` | two cases |
| `docs/conventions.md`, `docs/plugin-vision.md`, `docs/glossary.md` | one line each |
| `docs/human-documentation/src/...` | mirrors of the changed files (write-only) |

---

## 1. Values that do not count as an edit

- [x] **Tests first** in `PresetLibraryTests.cpp` (reported bug, testing rule 1; no new file, cap 58 untouched):
  - "view-only values never mark a saved preset modified": `saveAs("Lead")`; write `EffectConfigs::viewID` lane `viewZoomLane` to `1.5f` and `positionID` element 0 lane 0 to `40.0f` through `processor.getDomainStateRegistry()`; set the `ParameterConfigs::modWheelID` parameter to normalised `0.7f` with `setValueNotifyingHost`; expect `! controller.isModified()`; then `setOctave(processor, 2)` and expect `controller.isModified()`.
  - "a view-only value still saves and loads": write zoom `1.5f`, `saveAs("Lead")`, write zoom `1.0f`, `load("Lead.addictive")`, expect zoom `1.5f` within `1.0e-6f`.
  - Add `#include "Core/Parameters/EffectConfigs.h"`.
- [x] `DomainStateConfigs.h`, `EntryDeclaration`, after `defaultActiveCount`:
  ```cpp
  /** Whether changing this entry marks its preset modified; false for view state a preset saves but nobody edits as sound. */
  bool countsAsEdit = true;
  ```
- [x] `DomainStateConfigs.h` declarations gain `, -1, false` after their default generator: `keyboardScaleKeyID`, `keyboardScaleTypeID`, `keyboardScaleModeID`, `lfo1GridXID`, `lfo1GridYID`, `lfo1SnapID`.
- [x] `DomainStateConfigs.h` effects loop: append `spec.countsAsEdit` after `spec.defaultActiveCount`.
- [x] `EffectConfigs.h`, `EntrySpec`, after `defaultActiveCount`:
  ```cpp
  /** Whether changing it marks a preset modified; false for the canvas layout and view. */
  bool countsAsEdit = true;
  ```
  - `positionID` and `viewID` rows gain `, false` after their `-1`.
- [x] `DomainStateRegistry.h`: `Entry` gains `bool countsAsEdit = true;`; public accessor beside `getKind()`:
  ```cpp
  /** Whether changing this entry marks its preset modified. True for an invalid handle, which is the neutral reading. */
  [[nodiscard]] bool countsAsEdit(Handle handle) const noexcept;
  ```
- [x] `DomainStateRegistry.cpp`: `build()` sets `entry->countsAsEdit = declaration.countsAsEdit;`; the accessor is `auto* entry = entryFor(handle); return entry == nullptr || entry->countsAsEdit;`.
- [x] `ParameterConfigs.h`, after `modWheelID`:
  ```cpp
  /** Whether moving `parameterId` marks a preset modified; false for the two performance wheels, which a preset still saves. */
  [[nodiscard]] static bool countsAsEdit(const juce::String& parameterId)
  {
      return parameterId != pitchBendID && parameterId != modWheelID;
  }
  ```
- [x] `PresetTarget.h`: the `readOwnedValues()` doc becomes "Clears `out` and fills it with every owned value that counts as an edit, in a fixed order, for the modified check."
- [x] `GlobalPresetTarget::readOwnedValues()`:
  ```cpp
  for (const auto* parameter : parameters.getAudioProcessorValueTreeState().processor.getParameters())
      if (const auto* ranged = dynamic_cast<const juce::RangedAudioParameter*>(parameter);
          ranged == nullptr || ParameterConfigs::countsAsEdit(ranged->getParameterID()))
          out.push_back(parameter->getValue());

  for (const auto handle : domainState.getAllHandles())
      if (domainState.countsAsEdit(handle))
          domainState.appendValues(handle, out);
  ```
  - Add `#include "Core/Parameters/ParameterConfigs.h"`.
- [x] `ScopePresetTarget::readOwnedValues()`: skip `id` when `! ParameterConfigs::countsAsEdit(id)`, and skip `handle` when `! domainState.countsAsEdit(handle)`.
- [x] Run `python scripts/run_unit_tests.py --filter PresetLibrary`, then the full `python scripts/run_unit_tests.py`.
- [x] Docs:
  - `docs/conventions.md`, after "A destructive action confirms through ConfirmPopupComponent": new `### A view value is saved but never counts as an edit (settled 2026-10-24)` with the one line "A value that only changes the view or a performance gesture is declared `countsAsEdit = false`: a preset saves and loads it, and changing it never marks the preset modified."
  - `docs/plugin-vision.md`, presets "Implementation design", after the asterisk bullet: "Canvas pan/zoom, effect face positions, the LFO grid and snap, the keyboard highlight scale and the two wheels are saved but never mark a preset modified (developer, 2026-10-24)."
  - `docs/glossary.md`, before "Confirm popup": `### Counts as an edit` — "*(presets, built 2026-10-24)* — Whether changing a saved value marks its preset modified; view state and the wheels do not."
  - Mirrors updated: `DomainStateConfigs.md`, `DomainStateRegistry.md`, `EffectConfigs.md`, `ParameterConfigs.md`, `GlobalPresetTarget.md`, `ScopePresetTarget.md` under `docs/human-documentation/src/Core/...`, each gaining a 2026-10-24 history line with the developer's reason.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Commit `fix(presets): view state is saved but never marks a preset modified`; set this plan's Status to finished and fix-2's to active.
