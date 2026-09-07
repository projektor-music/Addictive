# Sweep plan 9 — Dial the testing suite back

> ⛔ **DO NOT START THIS PLAN YET.**
> This is plan **9 of a sequenced set of nine** cut from the 2026-09-06 testing sweep. The order is
> fixed: **1 phase engine → 2 locked slot → 3 empty slot → 4 vertical viewport → 5 editor layout →
> 6 insert face → 7 presentation → 8 parameter scopes → 9 testing dial-back.**
> Finish [`2026-09-06_sweep-8-parameter-scopes.md`](docs/plans/2026-09-06_sweep-8-parameter-scopes.md)
> first. This is the last plan in the set.

---

## Status

**Last completed:** nothing — blocked on plan 8.
**Next:** Chapter 1.
**Drift:** none. Verified against the tree on 2026-09-07.

---

## Why

The suite is 65 unit-test files, 592 cases and 22,693 lines plus 69 screenshot keys, and most of it
asserts numbers read off the implementation rather than logic with a right answer. This plan deletes
that half and writes the rules that stop it growing back.

---

## Files to be touched

| File | What happens to it |
|---|---|
| 31 files in `src/Tests/UnitTests/` (Chapter 1) | **Deleted** |
| `src/Tests/UnitTests/ScopedEditorScale.h` | **Deleted** — used only by deleted suites |
| `src/Tests/ScreenshotTestRunner.cpp` | 66 of 69 entries deleted, with the helpers they alone used |
| `tests/screenshots/` | 29 of 32 folders deleted; the three survivors keep one PNG each |
| `docs/conventions.md` | "Testing" gains the six rules in Chapter 3 |
| `CLAUDE.md` | Testing section points at those rules |
| `docs/structure.md` | Lines 222 and 297 updated |
| `docs/human-documentation/src/Tests/ScreenshotTestRunner.md` | Updated to three entries |

---

## Chapter 1 — Delete the layout unit-test suites

Every file below asserts positions, sizes, insets, spacing or interaction feel, all of which is
verified by eye. Deleting them removes 269 cases and ~9,670 lines; everything not listed stays.

- [ ] Delete these 31 files from `src/Tests/UnitTests/`:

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

- [ ] Delete `src/Tests/UnitTests/ScopedEditorScale.h`.
- [ ] Keep `StubHarmonicInsert.h` (used by `OvertoneCookTests`) and `StubInsertLibrary.h` (used by
      `ScreenshotTestRunner.cpp`).
- [ ] Run `python scripts/run_unit_tests.py` — 34 files, 323 cases, all passing.
- [ ] Commit.

---

## Chapter 2 — Cut the screenshot suite to three keys

One key per top-level screen; per-widget keys catch nothing manual testing misses.

- [ ] In `ScreenshotTestRunner::registerEntries()` keep exactly `HarmonicEditor::HarmonicEditor`
      (L539), `EffectsStripComponent::EffectsStripComponent` (L745) and
      `OvertoneComponent::OvertoneComponent` (L1291); delete the other 66 `entries.push_back` calls.
- [ ] Delete every member, helper and `#include` in that file left unused by the three survivors.
- [ ] Delete every folder under `tests/screenshots/` except `HarmonicEditor/`,
      `EffectsStripComponent/` and `OvertoneComponent/`.
- [ ] In those three, delete every PNG that is not `<KeyName>_idle.png` — the variant, `.new` and
      `.diff` files all go.
- [ ] Run `python scripts/run_screenshot_tests.py --details` — three keys, all matching.
- [ ] Commit.

---

## Chapter 3 — The rules that stop it growing back

Without these the suite regrows, because every plan currently reads "add a test" as free.

- [ ] Add these six rules to the top of `docs/conventions.md` → "Testing (`src/Tests/`)", above the
      existing bullets:

  1. A unit test exists only for logic with a right answer independent of the implementation: DSP and
     tuning math, serialization round-trips, registry and config lookups, state-machine transitions,
     and a bug that was actually reported.
  2. Nothing whose expected value is read off the implementation gets a test — positions, sizes,
     insets, spacing, fonts, colours, hover, drag feel — because that is verified by eye.
  3. The screenshot suite is three keys, one per top-level screen; a fourth needs the developer's
     explicit approval.
  4. The screenshot suite runs at most once per plan, at the end, never per checkbox.
  5. The unit-test suite may not exceed 34 files without the developer saying so, and adding one
     means naming which category in rule 1 it falls under.
  6. A plan states "not testable" once per chapter, never per checkbox.

- [ ] Delete the existing "Assert on a countable property" and "A harness that fails silent" bullets'
      trailing paragraphs down to one sentence each.
- [ ] Commit.

---

## Chapter 4 — Update the docs

- [ ] `CLAUDE.md` → "Testing": replace the two bullets with a pointer to the six rules above.
- [ ] `docs/structure.md` L222: cut the `ScreenshotTestRunner` description to one sentence naming the
      three surviving keys.
- [ ] `docs/structure.md` L297: cut the `screenshots/` description to one sentence.
- [ ] `docs/human-documentation/src/Tests/ScreenshotTestRunner.md`: update to three entries.
- [ ] Run `python scripts/check_doc_links.py` — zero findings.
- [ ] Commit.
