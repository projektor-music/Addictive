# t9 — The Assign tab's menu splits the matrix per row and disables empty folders

Plan 9 of the set t1..t9; implemented early, as it touches nothing the others do.

## Status

- Finished: chapters 1 and 2 done (eed1cb7, 77c7fb6).
- Drift: none found at writing (2026-12-06).

## Decisions (developer, 2026-12-06)

- Mix > Matrix splits into one folder per source row, M1 to M8, each holding that row's cells as "To M2 Amount" and "To Channel 1 Level"; *rejected:* one folder per destination column, and the two halves split before the rows.
- A top folder with nothing to modulate is a disabled, dimmed entry instead of a folder holding "Nothing to Modulate Yet".
- A matrix card's name gains the row as its own line, Mix / Matrix / M1 / To M2 Amount, as an insert target's already runs to four lines.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/Matrix/ModTargetPath.cpp` | the row level |
| `src/Modulation/Matrix/ModMatrixTargetMenu.h/.cpp` | disabled empty folders |
| `src/Modulation/Matrix/ModMatrixComponent.cpp` | comment on the empty id |
| `src/Tests/UnitTests/ModulationRouterTests.cpp` | cases updated first |
| `res/manual/mod-matrix.md` | the menu |

## 1. The menu

- [x] In "the add-parameter menu opens on five top folders…", replace the placeholder check with `expect(empty[1].children.empty() && ! empty[1].enabled, "an empty top folder is a disabled entry")`.
- [x] Add "a matrix target sits under its source row": `ModTargetPath::of(ModulationTargets::modAmountTarget(0, 1), state, {})` equals `{ { "Mix" }, { "Matrix" }, { "M1" }, { "To M2 Amount" } }` and `sendLevelTarget(2, 0)` gives `{ "Mix" }, { "Matrix" }, { "M3" }, { "To Channel 1 Level" }`.
- [x] `ModTargetPath::of`, matrix branch: with `const int index = number - ModulationTargets::mixerTargetBase;` and `const auto row = MixConfigs::slotName((index % 64) / Constants::matrixSlotCount);`, return `{ { "Mix" }, { "Matrix" }, { row }, { stripParent(name, row) } }`.
- [x] `ModMatrixTargetMenu::build`: an empty top folder becomes `MenuNode node { name, "", {} }; node.enabled = false;` in place of the placeholder child; the header comment's last sentence reads "An empty top folder is a disabled leaf."
- [x] `ModMatrixComponent.cpp`: the comment "The placeholder in an empty folder has no id and adds nothing." reads "A disabled empty folder has no id and adds nothing."
- [x] Run `python scripts/run_unit_tests.py --filter ModulationRouterTests` behind the banner; it passes.
- [x] Commit `feat(assign): the matrix splits per row, and an empty folder is disabled`.

## 2. Docs

- [x] `res/manual/mod-matrix.md`: where the '+' menu is described, add "Mix > Matrix holds one folder per row, M1 to M8, and a top folder with nothing to modulate is dimmed."
- [x] Commit `docs: the Assign tab's menu per matrix row`.
