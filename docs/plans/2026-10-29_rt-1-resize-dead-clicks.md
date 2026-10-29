# Round 2026-10-29, plan 1 — clicks die above the dock after a resize

First of seven sequenced plans (rt-1 → rt-2 → rt-3 → rt-4 → rt-5 → rt-6 → rt-7); rt-1 is finished; rt-2 is active.

## Status

- **Last completed:** chapter 1 (2ee415c) — plan finished.
- **Next:** rt-2.
- **Drift:** none.

## Settled decisions

- The cause is `PanelComponent::updateChildVisibility()` calling `child->setInterceptsMouseClicks(shouldBeVisible, shouldBeVisible)`, which turns the editor's two mouse-transparent `NavigationRegionComponent`s (`headerRegion`, `tabContentRegion`, children of `mainPanel`) into click catchers over the header and the tab area on the first resize.
- The fix deletes that call, since JUCE never routes a click to an invisible component, so the call only ever did harm.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/General/PanelComponent.cpp` | delete one line in `updateChildVisibility()` |
| `src/Tests/UnitTests/EditorLayoutTests.cpp` | one new case, written first |
| `docs/lessons.md` | one entry via `scripts/manage_lessons.py` |
| `docs/human-documentation/src/Graphics/Components/General/PanelComponent.md` | mirror updated (write-only) |

---

## 1. Navigation regions stay mouse-transparent

A panel's visibility pass must not overwrite a child's own mouse setting.

- [x] `EditorLayoutTests.cpp`, written first, category "a bug that was actually reported": add `beginTest("after a resize the header and tab area still take clicks")`, building the processor and editor the way the "construction alone leaves the generate tab laid out" case does, then `editor.setSize(Constants::width + 200, Constants::height)` and `editor.setSize(Constants::width, Constants::height)`.
- [x] In that case, for the points `{ Constants::tabButtonWidth / 2, Constants::headerHeight / 2 }` and `{ editor.getWidth() / 2, Constants::headerHeight + 40 }`, `expect(dynamic_cast<NavigationRegionComponent*>(editor.getComponentAt(point)) == nullptr)`, including `"Graphics/Navigation/NavigationRegionComponent.h"`.
- [x] Run `python scripts/run_unit_tests.py --filter EditorLayoutTests` behind the rule 6 banner and confirm the new case fails.
- [x] `PanelComponent.cpp`, `updateChildVisibility()`: delete `child->setInterceptsMouseClicks(shouldBeVisible, shouldBeVisible);` and nothing else.
- [x] Rerun the filtered suite; every case passes.
- [x] `python scripts/manage_lessons.py --action add --tags "ui,mouse" --files "src/Graphics/Components/General/PanelComponent.cpp" --desc "A panel's visibility pass once called setInterceptsMouseClicks(true, true) on every visible child, which silently made mouse-transparent overlay children swallow every click after a resize."`
- [x] Update the `PanelComponent` mirror under `docs/human-documentation/` to drop any mention of the visibility pass setting mouse interception.
- [x] Commit `fix(ui): a resize no longer leaves the header and tab area deaf to clicks`, tick, update Status.
