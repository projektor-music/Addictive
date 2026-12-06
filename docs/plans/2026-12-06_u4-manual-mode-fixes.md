# u4 — Manual mode: a second click closes, every chapter outlines, the add button is its square, one Bend Range entry

Plan 4 of the set u1..u8, run in order u1 → u8.

## Status

- Finished: chapters 1–4 done (650acb8, f254dcf, 1d6e971, 2cfe4d0).
- Drift: `EditorLayoutTests`' removal test read the '+' slot's top as its row's top, so it now measures the row back from the centred square.
- Drift: the toggle test's red step was the missing `toggleEntryFor()`, a compile failure, since the test calls it directly.

## Decisions

- In manual mode a click on an element whose entry is already showing closes the tooltip instead of reopening it (developer).
- Chapters outline like entries, because the Generate tab and the Mod Matrix page opened an entry with no outline (developer); every panel background that opens an overview now shows its outline too.
- The add-generator button's component is exactly its painted square, so its outline, its click area and the area that spares the open menu are one square (developer reported the outline around the whole row and a menu that would not close).
- Bend Up and Bend Down share one manual entry, Bend Range, outlined as one region (TODO says "blend up and blend down", meaning these two labels).

## Files to be touched

| File | Change |
|---|---|
| `src/Manual/ManualModeController.h/.cpp` | `toggleEntryFor()`, `isTooltipShowing()` |
| `src/Manual/ManualModeOverlayComponent.cpp` | a click toggles; chapters outline |
| `src/PluginEditor.h` | `friend class ManualCoverageTests;` |
| `src/Tests/UnitTests/ManualCoverageTests.cpp` | one test |
| `src/Generate/GeneratorAddSlotComponent.h/.cpp` | the component is the square |
| `src/Generate/GeneratorListComponent.cpp` | places the square |
| `src/Manual/ManualAnchors.h/.cpp` | `keyboardBendRange` |
| `src/Keyboard/KeyboardStripComponent.cpp` | both bend labels take it |
| `res/manual/keyboard.md` | one Bend Range entry |
| `docs/plugin-vision.md` | §9 revision line |

## 1. A second click closes

Reopening the showing entry was a reported bug, so it gets a test written first (testing rule 1, a reported bug).

- [x] `ManualModeController.h` gains, public:

  ```cpp
  /** Closes the tooltip when `component` resolves to the entry it shows, and otherwise shows `component`'s entry as showEntryFor() does. */
  void toggleEntryFor(juce::Component& component);

  /** Whether a tooltip is open. */
  [[nodiscard]] bool isTooltipShowing() const noexcept { return tooltip != nullptr; }
  ```

- [x] `PluginEditor.h` adds `friend class ManualCoverageTests;` beside the two existing test friends.
- [x] `ManualCoverageTests` gains `beginTest("a click on the element whose entry shows closes it")` inside `withEditor`: arm `editor.manualMode`, call `toggleEntryFor(*editor.keyboardStrip)` and expect `isTooltipShowing()`, call it again and expect it closed, then call it on `*editor.keyboardStrip` and on `*editor.generatePanel` in turn and expect it showing.
- [x] Run `python scripts/run_unit_tests.py --filter ManualCoverage` behind the banner; the new test fails.
- [x] `toggleEntryFor()`: `if (tooltip != nullptr && resolveAnchor(component) == tooltipAnchor) { closeTooltip(); return; }`, then `showEntryFor(component)`.
- [x] `ManualModeOverlayComponent::mouseDown` calls `controller.toggleEntryFor(*target)` where it called `showEntryFor`.
- [x] Run the same filter behind the banner; it passes.
- [x] Commit `fix(manual): a second click on the shown element closes its tooltip`.

## 2. Outlines and the add button

Chapters outline, and the add button's outline and click area become its square.

- [x] `ManualModeOverlayComponent::refreshOutlines` drops `entry->isChapter ||` from the skip, with the comment "Chapters outline too, so a background that opens an overview shows where it does."
- [x] `GeneratorAddSlotComponent.h`: `hitTest()` and `getSquareBounds()` go, and it gains `/** The painted square's side, which is this component's whole size. */ [[nodiscard]] int getSquareSize() const noexcept;` returning `config.getDummySquareSize()`; the class comment adds "Sized to its square by its owner, so its outline, its click area and its menu's anchor are the square."
- [x] `GeneratorAddSlotComponent.cpp`: `paint()` passes `getLocalBounds()`, and `openMenu()` calls `menu->showFor(*this, getLocalBounds())`.
- [x] `GeneratorListComponent::resized` places it with `addSlot->setBounds(juce::Rectangle<int>(0, y, width, config.getAddSlotHeight()).withSizeKeepingCentre(addSlot->getSquareSize(), addSlot->getSquareSize()))`.
- [x] Not testable: outlines and hit areas are read off the screen (testing rule 2).
- [x] Commit `fix(manual): chapters outline, and the add button is its square`.

## 3. Bend Range

- [x] `ManualAnchors.h` gains `/** The keyboard's two bend range labels, one entry. */ inline const juce::String keyboardBendRange { "keyboard.bendRange" };`, and `ManualAnchors::all()` lists it after `keyboardKeys`.
- [x] `KeyboardStripComponent.cpp` calls `ManualAnchor::set(*bendUpLabel, ManualAnchors::keyboardBendRange)` and the same for `bendDownLabel`.
- [x] `res/manual/keyboard.md`: the Bend Up and Bend Down entries become one `## Bend Range {#keyboard.bendRange}` entry.
- [x] Its Beginner band: "How many semitones the wheel bends up, in the top label, and down, in the bottom label shown as a negative number."
- [x] Its Advanced band: "Set the two differently, such as 2 up and -12 down, to get both subtle bends and deep dives from one wheel."
- [x] Its Expert band: "Up runs from 0 to 48 semitones and down from 0 to -48, defaults 12 and -12, and the lower label takes a typed negative number."
- [x] Run `python scripts/run_unit_tests.py --filter ManualCoverage` behind the banner; it passes.
- [x] Commit `docs(manual): one Bend Range entry for both bend labels`.

## Layout spec

- Manual outlines keep their width and colour; chapters gain them at their components' bounds.
- Add button: the insert slot config's dummy square, centred in the add row as it is drawn today; only its component shrinks to it.
- Bend labels: unchanged on screen, outlined as one merged region.
- Every rule in `docs/design-standard.md` was checked: the menu still opens below the square with room, pressing the square while its menu is open closes it, and no element moves.

## 4. Docs

- [x] `docs/plugin-vision.md` §9 "Implementation design": add "*Revised 2026-12-06:* chapters outline like entries, and a second click on the element whose entry shows closes it, because the Generate tab and the Mod Matrix page opened an entry with no outline and a second click reopened it (developer)."
- [x] Append to `docs/human-documentation/src/Manual/ManualModeOverlayComponent.md` one paragraph: "Since 2026-12-06 chapters outline too and a click toggles the shown entry, because the developer found entries that opened with no outline and could not be closed by clicking again."
- [x] Commit `docs: manual mode outlines chapters and toggles`.
