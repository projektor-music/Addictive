# Round 10 — Popup modulation rows and waveform view buttons

First of the sequenced set `round-10` → `round-11` → `round-12` → `round-13` → `round-14` → `round-15`, cut from TODO.txt's "latest testing" notes on 2026-10-05.

## Status

- **Finished** 2026-10-05.
- Last completed: chapter 2.
- Next: nothing; `round-11` is active.
- Drift: none.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Configs/ConfigFactory.cpp` | `ParameterPopup` width, `ModulationRow` widths, `WaveformDisplayButtonIcon_*` colours |
| `docs/human-documentation/src/Graphics/Units/ModulationRowComponent.md` | the new widths' reason |
| `docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md` | the view buttons' states |

## Shared rules for every chapter

- Run `python scripts/check_comments.py` before each commit; it must report 0 findings (comments avoid the words "chapter", "plan" and ".md").
- Values only: no class, signature or key is added or removed in this plan.

---

## 1. Modulation rows give the source name room

The source name in a parameter popup's modulation row gets 17px today (popup 150, padding 6, accent 3, depth 68, bipolar 30, remove 20), so the popup widens and the three controls beside the name shrink.

- [x] In `ConfigFactory.cpp`, the `parameterPopupConfigs.emplace(ParameterPopup, ...)` call's `fixedWidth` changes from `150` to `190`.
- [x] In the same file, the `modulationRowConfigs` registration `ModulationRowConfig(ModulationRowTextLabelStatic, ModulationRowTextLabelDraggable, ModulationRowBipolarButton, ModulationRowButtonIcon, 3, 68, 30, 20, 22, ModulationRow_Padding)` becomes `..., 3, 56, 24, 18, 22, ModulationRow_Padding)` (accent 3, depth 56, bipolar 24, remove 18), which leaves the name 55px after the row's 6px horizontal padding.
- [x] Update the row's mirrored doc with one sentence: the popup was widened and the depth, bipolar and remove widths cut because "Mod Wheel" did not fit.
- [x] Commit: `fix(modulation): popup rows give the source name room`.

Not testable (sizes, rule 2).

## 2. Waveform view buttons hover and show the selected view

The three view buttons (`WaveformDisplayComponent::viewButtons`) already receive `setToggleState()` in `refreshControls()`, but their colour keys have no Hover or Select entry, so they take the main tab buttons' palette.

- [x] In `ConfigFactory.cpp`, replace the three `WaveformDisplayButtonIcon_*` registrations with the `TabButton_*` values, keeping the keys separate (rule 7):
  ```cpp
  stateColorConfigs.emplace(WaveformDisplayButtonIcon_Background,
      StateColorConfig(ColorManager::Background_2, { {Hover, ColorManager::Background_3}, {Select, ColorManager::Selected} }));
  stateColorConfigs.emplace(WaveformDisplayButtonIcon_Icon,
      StateColorConfig(ColorManager::Text_alt, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
  stateColorConfigs.emplace(WaveformDisplayButtonIcon_Outline,
      StateColorConfig(ColorManager::Foreground_2, { {Hover, ColorManager::Foreground_3}, {Select, ColorManager::Foreground_2} }));
  ```
- [x] Add one comment line above them: `// The main tab buttons' palette, so a selected view reads like a selected tab.`
- [x] Update `WaveformDisplayComponent`'s mirrored doc with one sentence saying the view buttons share the tab buttons' palette.
- [x] Run `python scripts/run_screenshot_tests.py` once; when the only differences are the waveform view buttons, approve them with `--approve`.
- [x] Commit: `fix(waveform): view buttons hover and show the selected view`.
- [x] Tick this plan's boxes, set Status to finished, and set `2026-10-05_round-11-minimized-dock-bar.md`'s Status to active, in the same commit.

Not testable (colours, rule 2).
