# Sweep plan 9 — Dial the testing suite back

> ✅ **FINISHED 2026-09-12.** Plan **9 of a sequenced set of nine** cut from the 2026-09-06 testing
> sweep, and the last of it; the whole set is done.

---

## Status

**Last completed:** Chapter 4 — the plan is finished.
**Next:** nothing in this plan.
**Drift:** re-validated on 2026-09-12 — plans 7 and 8 added five unit-test files and two screenshot
folders since this was written, so the totals below are restated and the file lists are unchanged.

---

## Why

The suite is 70 unit-test files and 34 screenshot folders, and most of it
asserts numbers read off the implementation rather than logic with a right answer. This plan deletes
that half and writes the rules that stop it growing back.

---

## Files to be touched

| File | What happens to it |
|---|---|
| 31 files in `src/Tests/UnitTests/` (Chapter 1) | **Deleted** |
| `src/Tests/UnitTests/ScopedEditorScale.h` | **Deleted** — used only by deleted suites |
| `src/Tests/ScreenshotTestRunner.cpp` | 71 of 74 entries deleted, with the helpers they alone used |
| `tests/screenshots/` | 31 of 34 folders deleted; the three survivors keep one PNG each |
| `docs/conventions.md` | "Testing" gains the six rules in Chapter 3 |
| `CLAUDE.md` | Testing section points at those rules |
| `docs/structure.md` | Lines 222 and 297 updated |
| `docs/human-documentation/src/Tests/ScreenshotTestRunner.md` | Updated to three entries |

---

## Chapter 1 — Delete the layout unit-test suites

Every file below asserts positions, sizes, insets, spacing or interaction feel, all of which is
verified by eye; everything not listed stays, including the five files plans 7 and 8 added.

- [x] Delete these 31 files from `src/Tests/UnitTests/`:

  ```
  AhdsrGraphLayoutTests.cpp          AhdsrTensionDragTests.cpp
  BaseComponentInsetTests.cpp        BaseComponentLayoutRowTests.cpp
  ButtonTextToggleTests.cpp          EffectsStripLayoutTests.cpp
  FloatingLayerTests.cpp             FloatingWindowTests.cpp
  HarmonicEditorParameterSpaceTests.cpp  HarmonicGlobalsTests.cpp
  InsertEditorWindowTests.cpp        InsertReorderTests.cpp
  InsertSlotTests.cpp                MeasuredViewTimerTests.cpp
  MeasuredViewTraceTests.cpp         MenuListNestingTests.cpp
  MenuListPlacementTests.cpp         MenuListScaleTests.cpp
  MenuListScrollTests.cpp            MenuListWidthTests.cpp
  ModulatorDockLayoutTests.cpp       MusicalScaleComponentTests.cpp
  OutputSectionComponentTests.cpp    OvertoneExitArrowTests.cpp
  OvertoneRowDividerTests.cpp        PanelComponentTests.cpp
  ParameterPopupComponentTests.cpp   RepeatedCycleTests.cpp
  ScrollBarHorizontalTests.cpp       TextEntryComponentTests.cpp
  TuningPanelComponentTests.cpp
  ```

- [x] Delete `src/Tests/UnitTests/ScopedEditorScale.h`.
- [x] Keep `StubHarmonicInsert.h` (used by `OvertoneCookTests`) and `StubInsertLibrary.h` (used by
      `ScreenshotTestRunner.cpp`).
- [x] Run `python scripts/run_unit_tests.py` — 39 files left, all passing.
- [x] Commit.

---

## Chapter 2 — Cut the screenshot suite to three keys

One key per top-level screen; per-widget keys catch nothing manual testing misses.

- [x] In `ScreenshotTestRunner::registerEntries()` keep exactly `HarmonicEditor::HarmonicEditor`,
      `EffectsStripComponent::EffectsStripComponent` and `OvertoneComponent::OvertoneComponent`;
      delete the other 71 `entries.push_back` calls.
- [x] Delete every member, helper and `#include` in that file left unused by the three survivors.
- [x] Delete every folder under `tests/screenshots/` except `HarmonicEditor/`,
      `EffectsStripComponent/` and `OvertoneComponent/`.
- [x] In those three, delete every PNG that is not `<KeyName>_idle.png` — the variant, `.new` and
      `.diff` files all go.
- [x] Run `python scripts/run_screenshot_tests.py --details` — three keys, all matching at 0.00%.
- [x] Commit.

---

## Chapter 3 — The rules that stop it growing back

Without these the suite regrows, because every plan currently reads "add a test" as free.

- [x] Add these six rules to the top of `docs/conventions.md` → "Testing (`src/Tests/`)", above the
      existing bullets:

  1. A unit test exists only for logic with a right answer independent of the implementation: DSP and
     tuning math, serialization round-trips, registry and config lookups, state-machine transitions,
     and a bug that was actually reported.
  2. Nothing whose expected value is read off the implementation gets a test — positions, sizes,
     insets, spacing, fonts, colours, hover, drag feel — because that is verified by eye.
  3. The screenshot suite is three keys, one per top-level screen; a fourth needs the developer's
     explicit approval.
  4. The screenshot suite runs at most once per plan, at the end, never per checkbox.
  5. The unit-test suite may not exceed 39 files without the developer saying so, and adding one
     means naming which category in rule 1 it falls under.
  6. A plan states "not testable" once per chapter, never per checkbox.

- [x] Delete the existing "Assert on a countable property" and "A harness that fails silent" bullets'
      trailing paragraphs down to one sentence each.
- [x] Commit.

---

## Chapter 4 — Update the docs

- [x] `CLAUDE.md` → "Testing": replace the two bullets with a pointer to the six rules above.
- [x] `docs/structure.md`: cut the `ScreenshotTestRunner` description to one sentence naming the
      three surviving keys, and drop the 31 deleted suites' rows from the tree.
- [x] `docs/structure.md`: cut the `screenshots/` description to one sentence.
- [x] `docs/human-documentation/src/Tests/ScreenshotTestRunner.md`: update to three entries.
- [x] Run `python scripts/check_doc_links.py` — zero findings, after 13 mirrored docs lost a link to a deleted suite.
- [x] Commit.
