# t5 — Header menus open below, and a lone effect menu stays narrow

Plan 5 of the set t1..t9, run in order t1 → t9.

## Status

- Finished: chapters 1–3 done (4982eac, 864fed3, 2af8f4e).
- Drift: none found at writing (2026-12-06).

## Decisions

- Every menu opened from a header opens with its first row right below the button or header it came from, never over it.
- That covers the preset browser's menu button in every header and window title bar, the floating windows' title-bar menu, the console's menu button, and the card-header right-click menus of generators, modulators, effect faces and insert slots.
- A menu without room below for every row opens above its anchor when above has that room, per the design standard.
- In an effect window's top row a flexible item never takes more than half the row, so a lone menu (Distortion's) is as wide as either of two and its list no longer spans the window.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/Interactive/MenuListComponent.h/.cpp` | `showBelow()` |
| `src/Graphics/Units/PresetBrowserComponent.cpp` | menu button opens below |
| `src/Graphics/Units/WindowMenuComponent.cpp` | title-bar menu opens below |
| `src/Console/ConsoleComponent.cpp` | console menu opens below |
| `src/Graphics/Components/Interactive/CopyPasteMenu.cpp` | card-header menus open below |
| `src/Generate/Overtone/Units/InsertSlotComponent.cpp` | slot header menu opens below |
| `src/Effects/Canvas/EffectEditorLayout.h/.cpp` | flexible items capped at half the row |
| `docs/design-standard.md` | two rules |

## 1. showBelow

One entry point hangs a list from its anchor's bottom edge.

- [x] `MenuListComponent.h` gains, after `showFor()`:

  ```cpp
  /**
      showFor() hung from `anchorLocalArea`'s bottom edge, so the first row starts right below the anchor instead of over it.

      Opens above the anchor instead when the rows do not fit below and do fit above.

      @returns whether the list opened; false in the same cases as showFor().
  */
  bool showBelow(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea);
  ```

- [x] `MenuListComponent::showBelow` calls `showFor(anchor, anchorLocalArea.withTrimmedTop(anchorLocalArea.getHeight()))`; when that succeeded and `getY()` now sits above the anchor's bottom edge in the parent's coordinates (`fitInside()` slid it up) while `anchorArea.getY() >= getHeight()`, it moves to `setTopLeftPosition(getX(), anchorArea.getY() - getHeight())`.
- [x] Switch to `showBelow` with the same arguments: `PresetBrowserComponent.cpp` (the menu button), `WindowMenuComponent.cpp` (`toggleMenu`), `ConsoleComponent.cpp` (the menu button), `CopyPasteMenu::toggleFor`, and `InsertSlotComponent::openSlotMenu` (the header strip).
- [x] Not testable: placement is checked by eye (testing rule 2).
- [x] Commit `fix(ui): header menus open below their button`.

## 2. A lone menu's width

- [x] `EffectEditorLayout::layout`: `flexibleWidth` becomes `juce::jmin(spare / flexible, (row.getWidth() - gap) / 2)` when `flexible > 0`, with the comment "A flexible item never takes more than half the row, so a lone menu matches either of two and its list stays narrow."
- [x] `EffectEditorLayout.h`: the `TopItem` comment reads "One top-row item: its component, and its fixed width, or 0 to share the space left over up to half the row."
- [x] Not testable: a width read off the layout (testing rule 2).
- [x] Commit `fix(effects): a lone menu in an effect window is half the row wide`.

## Layout spec

- Header menus: x unchanged (the anchor's left edge, or its right edge when the list opens leftward); y is the anchor's bottom edge; row height, font and outline unchanged.
- At the 1300 × 720 minimum the dock header's preset menu has the dock's height below it; a menu whose rows do not fit there opens above, still inside the window.
- Distortion window at its preferred width W: the mode stepper is (W − 2 × 8 − 8) / 2 wide, the DC Filter toggle follows it after the 8 px gap at its fixed width, and the rest of the row stays empty.
- The other six effect windows have two flexible menus, each already half the row, so nothing moves.
- Every rule in `docs/design-standard.md` was checked: the list is fully inside the window, never covers its trigger, and keeps its text unelided at the narrower width (the longest mode, "Sine Fold", fits).

## 3. Rules and checks

- [x] `docs/design-standard.md` "Clipping and overflow": add "A menu opened from a header starts right below its button or header, never over it."
- [x] `docs/design-standard.md` "Sizing and consistency": add "A lone menu in a row of controls is no wider than it would be beside a second one."
- [x] Run `python scripts/run_unit_tests.py --filter LayoutLintTests` behind the banner; it passes.
- [x] Commit `docs(design): header menus open below, a lone menu stays narrow`.
