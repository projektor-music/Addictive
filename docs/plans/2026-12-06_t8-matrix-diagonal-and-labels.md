# t8 — The matrix diagonal stands out, and unfed slots read grey

Plan 8 of the set t1..t9, run in order t1 → t9.

## Status

- Finished: chapters 1 and 2 done (3ae2de9, 27556eb, and fe67dde for the drift below).
- Drift: drawn beneath the cells the diagonal tint hid under the opaque mode box, so it moved to `paintOverChildren()`.
- The MixTab key is left unapproved: its baseline predates the 2026-11-09 full-width matrix, which already made it differ before this set.

## Decisions

- The eight self-modulation cells of the matrix's first half get their own tint, `Text_header` at 12 %, so the diagonal reads apart from the blue modulation half (developer asked for a different colour).
- A row label M1–M8 draws in `Text_alt` grey while no held generator is cabled into that slot, and in `Text_main` otherwise.
- The matrix learns whether a slot is fed through a callback the editor sets, so the Mix folder stays free of the generator roster; unset reads as fed, which keeps the screenshot entry unchanged.

## Files to be touched

| File | Change |
|---|---|
| `src/Mix/UI/MixMatrixConfig.h` | `diagonalTintKey`, `emptyLabelKey`, `diagonalTintOpacity` |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | `MixMatrix_DiagonalTint`, `MixMatrix_LabelEmpty`, the new values |
| `src/Mix/UI/MixMatrixComponent.h/.cpp` | diagonal fill, label colour, `isSlotFed`, cable watch |
| `src/PluginEditor.cpp` | sets `isSlotFed` |
| `res/manual/mix.md` | one sentence |

## 1. The colours

- [x] `MixMatrixConfig` gains `ConfigKeys::StateColorType diagonalTintKey, emptyLabelKey;` after `labelKey` and `float diagonalTintOpacity;` after `glowOpacity`, each in the constructor, a getter (`getDiagonalTintKey()`, `getEmptyLabelKey()`, `getDiagonalTintOpacity()`), `describeFields()` and the defaulted `operator==`.
- [x] `ConfigKeys::StateColorType` gains `MixMatrix_DiagonalTint` and `MixMatrix_LabelEmpty`; `ConfigFactory.cpp` maps them to `ColorManager::Text_header` and `ColorManager::Text_alt` and passes `0.12f` as the diagonal opacity.
- [x] `MixMatrixComponent.h` gains `std::function<bool(int slot)> isSlotFed;` ("Whether a held generator is cabled into `slot`; unset reads as fed.") and the member `DomainStateRegistry::Handle cablesHandle;`.
- [x] The constructor resolves `cablesHandle` from `MixConfigs::generatorCablesID` and watches it with `watcher.watch(this, cablesHandle, watchRateDivisor, [this] { repaint(); })`, so a cable or a generator added or removed regreys the labels.
- [x] `MixMatrixComponent::paintOverChildren`, before the glow: for each `slot` below `Constants::matrixSlotCount`, fill `{ columnX(slot), rowY(slot), columnX(slot + 1) - columnX(slot), config.getRowHeight() }` with the diagonal tint at its opacity (drift: drawn beneath, it hid under the cell's opaque mode box, so it is drawn over the cell).
- [x] The row-label loop sets `colourOf(isSlotFed && ! isSlotFed(row) ? config.getEmptyLabelKey() : config.getLabelKey())` per row.
- [x] `PluginEditor.cpp`, after building `mixTab`: `mixTab->getMatrix().isSlotFed = [this](const int slot) { auto& roster = audioProcessor.getGeneratorRoster(); const auto fed = roster.getCables().generatorsOn(slot); return std::any_of(fed.begin(), fed.end(), [&roster](int generator) { return roster.contains(generator); }); };`.
- [x] Not testable: colours (testing rule 2).
- [x] Commit `feat(mix): the matrix diagonal has its own tint, and unfed slots read grey`.

## Layout spec

- Diagonal cell fill: exactly the cell's row band and column, over the cell's own controls at 12 %, so field and mode box both lighten; no element moves.
- Label colours change only; font, size and position stay.
- Design-standard rules checked: no text or outline changes, the state indication is a colour, not a hover.

## 2. Docs and checks

- [x] `res/manual/mix.md`: add "The self-modulation cells on the diagonal have their own tint, and a slot label is grey while no generator feeds it."
- [x] Run `python scripts/run_screenshot_tests.py` behind the banner once; the MixTab key is checked against `docs/design-standard.md`, and left unapproved because its baseline was already stale.
- [x] Commit `docs: the matrix diagonal and grey slot labels`.
