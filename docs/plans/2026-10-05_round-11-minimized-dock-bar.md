# Round 11 — The minimized modulation dock keeps its assignment bar

⛔ **Do not start this plan until `2026-10-05_round-10-popup-rows-and-view-buttons.md` is finished.** Order: `round-10` → `round-11` → `round-12` → `round-13` → `round-14` → `round-15`.

## Status

- **Finished** 2026-10-05.
- Last completed: chapter 2.
- Next: nothing; `round-12` is active.
- Drift: none.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/General/PanelComponent.h/.cpp` | `setKeptWhenMinimized()`, `minimizedHeight()`, two fields |
| `src/PluginEditor.cpp` | keeps the modulation bar when the dock minimizes |
| `src/Tests/UnitTests/EditorLayoutTests.cpp` | one new case |
| `docs/human-documentation/src/Graphics/Components/General/PanelComponent.md` | the kept child |
| `docs/glossary.md` | "kept child" |

## Shared rules for every chapter

- Run `python scripts/check_comments.py` before each commit; it must report 0 findings (comments avoid the words "chapter", "plan" and ".md").
- No new test file: the case joins `EditorLayoutTests`, so the cap of 53 is untouched.

---

## 1. Test first

A reported bug (rule 1): minimizing the dock hides the assignment bar, which must stay reachable.

- [x] Add to `EditorLayoutTests.cpp`, after `"the dock keeps its bottom edge when minimized"` (include `Graphics/Components/General/PanelComponent.h`):
  ```cpp
  beginTest("a minimized panel keeps the child it was told to keep");
  {
      PanelComponent panel(ConfigKeys::ModulationPanel);
      panel.setBounds(0, 0, 400, Constants::modulatorPanelHeight);

      juce::Component kept, other;
      panel.addAndMakeVisible(kept);
      panel.addAndMakeVisible(other);
      const int top = panel.getContentTop();
      kept.setBounds(0, top, 400, Constants::modulatorAssignBarHeight);
      other.setBounds(0, top + Constants::modulatorAssignBarHeight, 400, 100);
      panel.setKeptWhenMinimized(&kept, Constants::modulatorAssignBarHeight);

      panel.minimize();
      expect(kept.isVisible());
      expect(! other.isVisible());
      expectEquals(panel.getHeight(), top + Constants::modulatorAssignBarHeight);
      expectEquals(panel.getEffectiveHeight(Constants::modulatorPanelHeight), top + Constants::modulatorAssignBarHeight);

      panel.minimize();
      expect(kept.isVisible());
      expect(other.isVisible());
      expectEquals(panel.getEffectiveHeight(Constants::modulatorPanelHeight), Constants::modulatorPanelHeight);
  }
  ```
- [x] Commit: `test(panel): a minimized panel keeps its kept child` (red until chapter 2, as the manual set's test commits were).

## 2. The kept child

`PanelComponent::minimize()` collapses to `getContentTop()` and `updateChildVisibility()` hides every child while `minimized`, which is what hides the bar.

- [x] Add to `PanelComponent.h`, public, after `getEffectiveHeight()`:
  ```cpp
  /**
      Keeps `child` showing while minimized, the minimized height growing by `height` to hold it below the header.
      `child` must be this panel's child; nullptr clears it.
  */
  void setKeptWhenMinimized(juce::Component* child, int height);
  ```
- [x] Add private members after `bool floating = false;`:
  ```cpp
  // The one child minimize() leaves showing, and the height it is given below the header.
  juce::Component::SafePointer<juce::Component> keptChild;
  int keptHeight = 0;
  ```
  and a private helper after `headerStripHeight()`:
  ```cpp
  /** getContentTop(), plus the kept child's height when one is set. */
  [[nodiscard]] int minimizedHeight() const;
  ```
- [x] In `PanelComponent.cpp`:
  - `setKeptWhenMinimized()` stores both values (`keptHeight = child != nullptr ? height : 0`).
  - `minimizedHeight()` returns `getContentTop() + (keptChild != nullptr ? keptHeight : 0)`.
  - `getEffectiveHeight()` returns `minimized ? minimizedHeight() : fullHeight`.
  - `minimize()` computes `const int height = minimized ? minimizedHeight() : oldHeight;`.
  - `updateChildVisibility()` computes `bool shouldBeVisible = (! minimized || child == keptChild.getComponent()) && child->getY() >= lowerY;`.
- [x] Update the doc comments of `minimize()` and `getEffectiveHeight()` in the header: "header-only" becomes "header-only, plus the kept child's height when one is set".
- [x] In `PluginEditor.cpp`, right after `modulatorPanel->addChildComponent(modulationBar.get());`, add:
  ```cpp
  // The bar is the only way to arm a modulator, so it survives minimizing.
  modulatorPanel->setKeptWhenMinimized(modulationBar.get(), Constants::modulatorAssignBarHeight);
  ```
- [x] `layoutModulatorDock()` needs no change: it already places the bar at `getContentTop()` and hangs the cards from the panel's bottom, where the minimized pass hides them.
- [x] Run `python scripts/run_unit_tests.py --filter EditorLayoutTests`; it must pass.
- [x] Update `PanelComponent`'s mirrored doc (one sentence: why a kept child exists) and add `glossary.md` entry **Kept child** — "The one child a minimized panel leaves showing below its header, used by the modulation dock for its assignment bar."
- [x] Commit: `fix(modulation): the minimized dock keeps its assignment bar`.
- [x] Tick this plan's boxes, set Status to finished, and set `2026-10-05_round-12-manual-scope.md`'s Status to active, in the same commit.
