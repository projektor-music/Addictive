# Round 2026-10-29, plan 7 — remap slot: a header menu, toggles beside their amounts, a preview inside its frame

Seventh of seven sequenced plans (rt-1 → … → rt-6 → rt-7); finished.

## Status

- **Last completed:** chapters 1 (8a5206d), 2 (423ca7d) and 3 (cd1eab9) — plan finished, and with it the rt set.
- **Next:** nothing; the set is finished.
- **Drift:** chapter 1 put stand-ins in the slot so its commit built, replaced in chapter 2; the toggle labels "V"/"P"/"R" also replace the dim labels painted for an unreachable target; `insertSlotMenu` joined the known-anchor list in `ManualAnchors.cpp`; the remap editor keeps its own `DomainStateRegistry` reference, since the base's is private; the two screenshot keys were approved from the built exe, and both renders show only empty slots, so the occupied face is checked by eye.

## Settled decisions

- The header loses its three target toggles and holds the name, a menu button, the pop-out button and the remove button (developer).
- The menu holds Move Left, Move Right, Phase Cycles and Detach; Detach opens the editor straight into its own OS window, saving the click through the floating window (developer).
- The floating remap editor's title-bar menu holds Phase Cycles and Detach, without the moves (developer).
- Phase Cycles is a latching entry named by its state, "Phase Cycles: Off" or "Phase Cycles: On", shown only for an effect whose `InsertDescription::hasPhaseCycles` is true.
- The depth row reads V toggle, Vol amount, P toggle, Phase amount, R toggle, Ratio amount; toggles are 18 px squares labelled "V", "P", "R", and amounts show whole percent (developer).
- A toggle and its amount share one outline line, reading as one control.
- The preview's left and right edges line up with the depth row's outer edges, and its gap above (to the header) equals its gap below (to the depth row), both the slot's 5 px padding (developer).
- The preview's curve and fill are drawn 2 px below the outline's top and 1 px above its bottom, so a curve at either extreme stays inside the frame; the outline does not move (developer).
- Right-click on the header and the keyboard's alternative activation open the same menu as the menu button.

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/Overtone/Units/InsertSlotConfig.h` | fields revised |
| `src/Generate/Overtone/Units/InsertSlotComponent.h/.cpp` | header accessories, slot menu, depth row, preview box |
| `src/Generate/Overtone/Inserts/RemapInsert.cpp` | preview plot inset |
| `src/Generate/Overtone/Units/RemapEditorComponent.h/.cpp` | title-bar menu with Phase Cycles and Detach |
| `src/Core/Parameters/ParameterRegistry.cpp` | depth formats to whole percent |
| `src/Graphics/Configs/ConfigFactory.cpp` | slot config values, depth field font and margin |
| `src/Manual/ManualAnchors.h`, `res/manual/insert-slot.md` | menu anchor and entry |
| `docs/human-documentation/` mirrors | write-only |

## Layout spec

Default window (1300 wide): the slot is about 193 wide, its content 183 inside 5 px padding.

| Element | Box | Content |
|---|---|---|
| Header | slot width × 20 | name left, Main per the existing `InsertSlotHeader`; accessories right |
| Menu button | 20 × 20 accessory | `FloatingWindowMenuButtonIcon` glyph, 2 px clear of its outline |
| Pop-out button | 20 × 20 accessory, right of the menu button | `InsertSlotButtonIcon` |
| Remove button | the header's existing close button | unchanged |
| Preview | content width × (band height − 18 − 5), 5 below the header | outline 1 px at its box; curve plot inset 2 top, 1 bottom |
| Depth row | content width × 18, 5 below the preview, at the content bottom | three columns, 4 apart |
| Column | (183 × i / 3 … 183 × (i + 1) / 3), less 2 at each shared edge: 59, 57, 59 | |
| Toggle | 18 × 18 at the column's left | "V" / "P" / "R", Small 14, latching, square |
| Amount | column width − 17, starting at the toggle's right − 1 so the outlines share a line: 42, 40, 42 | Main 11, centred, no margin; "1000 %" is 30.3 px, 4.8 px clear each side |

Budget at the minimum window: the global scale step shrinks the slot as one picture, so every box above keeps its proportion; the preview's 24 px floor (`previewMinHeight`) is unchanged.

---

## 1. Config and formats

The slot's config describes the new header and row.

- [x] `InsertSlotConfig`: replace `int accessoryWidth` with `int toggleWidth`, add `int previewGap` after `columnGap`, delete `int popOutButtonSize`, and add `ConfigKeys::ButtonIconType menuButtonKey` after `popOutButtonKey`; each with its getter, its `describeFields()` row (`FieldBounds::nonNegative()` on ints) and its `@param`.
- [x] `ConfigFactory.cpp`, `InsertSlotComponent`'s config: `toggleWidth 18`, `depthHeight 18`, `previewMinHeight 24`, `columnGap 4`, `previewGap 5`, `dummyPlusSize 12`, `dummySquareSize 24`, `popOutButtonKey InsertSlotButtonIcon`, `menuButtonKey FloatingWindowMenuButtonIcon`.
- [x] `InsertSlotTextLabelDraggable`: text height 11; `InsertSlotTextLabelDraggable_Margin` becomes `EdgeConfig(0)`.
- [x] `ParameterRegistry.cpp`: the three insert depth parameters' `ParameterFormats::percent(..., decimalsForStep(ParameterConfigs::insertDepthStep))` become `ParameterFormats::percent(..., 0)`; the range and its 0.1 step are unchanged.
- [x] Not testable: sizes and formats are read by eye (testing rule 2).
- [x] Commit `refactor(overtone): insert slot config for a header menu and toggles in the depth row`, tick, update Status.

## 2. Header menu and depth row

The toggles move down beside their amounts and the header gains the menu.

- [x] `InsertSlotComponent.h`: rename `openMoveMenu()` to `openSlotMenu()` with the contract "Opens the slot menu under the header: Move Left, Move Right, Phase Cycles when the effect has it, and Detach when it has an expanded editor; a second call hides it.", rename `moveMenu` to `slotMenu`, add `std::unique_ptr<ButtonIconComponent> menuButton;`, and add `/** Opens the expanded editor if needed and detaches it into its own OS window. */ void detachExpandedEditor();`.
- [x] Constructor: `menuButton` from `config.getMenuButtonKey()`, `onClick` → `openSlotMenu()`, title "Slot Menu", anchor `ManualAnchors::insertSlotMenu`; the pop-out button stays as built; the header's `onContextClick` and `activateAlternative()` call `openSlotMenu()`.
- [x] Where the toggles were handed to `strip->setAccessories(accessories, config.getAccessoryWidth())`, hand `{ menuButton.get(), popOutButton.get() }` with `strip->getHeaderHeight()`, the pop-out only while it is visible; the toggles are added as children of the slot instead, each labelled "V", "P" or "R" with titles "Volume", "Phase" and "Ratio".
- [x] `openSlotMenu()` entries, in order: `{ "Move Left", moveLeftId }`, `{ "Move Right", moveRightId }`, then `{ chain.isPhaseCyclesOn(block) ? "Phase Cycles: On" : "Phase Cycles: Off", phaseCyclesId }` when `description.hasPhaseCycles`, then `{ "Detach", detachId }` when `description.hasExpandedEditor && layer != nullptr`; Phase Cycles calls `chain.setPhaseCyclesOn(block, ! chain.isPhaseCyclesOn(block))` and Detach calls `detachExpandedEditor()`; `phaseCyclesId` and `detachId` join the anonymous-namespace ids.
- [x] `detachExpandedEditor()`: `openExpandedEditor()`, then `layer->requestDetach(id)` for `id = layer->findWindowForOwner(this)` when it is valid and `! layer->isDetached(id)`.
- [x] `resized()`: each column from `columnAt(row, index)` puts its toggle at `column.removeFromLeft(config.getToggleWidth())` and its amount at that toggle's right − 1 to the column's right, both through `layoutRow()`; the separate pop-out placement in the preview corner is deleted.
- [x] `getPreviewBounds()`: `band.withTrimmedBottom(getDepthRowBounds().getHeight() + config.getPreviewGap())`, so the gap below matches the 5 px padding above.
- [x] `ManualAnchors.h`: add `inline const juce::String insertSlotMenu { "insertSlot.menu" };`; `res/manual/insert-slot.md`: add a "Slot Menu" entry for Move Left, Move Right, Phase Cycles and Detach, and update the target toggles' entry to say they sit beside their amounts.
- [x] Not testable: layout and wiring are read by eye (testing rule 2).
- [x] Commit `feat(overtone): the insert slot's menu and its toggles beside their amounts`, tick, update Status.

## 3. Preview inside its frame, and the floating editor's menu

The curve stays inside its outline, and the floating editor offers Phase Cycles too.

- [x] `RemapInsert::paintPreview()`: compute `const auto plot = area.withTrimmedTop(2).withTrimmedBottom(1);`, pass `plot` to `previewPointFor()` and the fill's closing points, and keep `g.drawRect(area, ...)` on `area`.
- [x] `RemapEditorComponent` also derives from `TitleBarAccessoryProvider` (`"Graphics/Components/Window/TitleBarAccessoryProvider.h"`), adding:
  ```cpp
  /** The title-bar menu button. */
  [[nodiscard]] juce::Component* getTitleBarAccessory() override;

  /** 20, the title bar's height. */
  [[nodiscard]] int getTitleBarAccessoryWidth() const override;

  /** Carries the window's Detach or Attach after Phase Cycles in this editor's menu; an empty action withdraws it. */
  bool adoptWindowAction(const juce::String& label, std::function<void()> action) override;
  ```
  and private members `std::unique_ptr<WindowMenuComponent> windowMenu;` (`FloatingWindowMenuButtonIcon`, `FloatingWindowMenuDropdown`), `juce::String windowActionLabel;`, `std::function<void()> windowAction;`, `DomainStateRegistry::Handle phaseCyclesHandle;` (resolved from `DomainStateConfigs::chainPhaseCyclesID`), `const int block;` and `void rebuildWindowMenu();`.
- [x] `rebuildWindowMenu()` sets the entries `{ "Phase Cycles: On" | "Phase Cycles: Off", "phaseCycles" }` and, when `windowAction` is set, `{ windowActionLabel, "window" }`; choosing Phase Cycles writes the block's element of `phaseCyclesHandle` through `domainState.set()`, flipping it; it is called from the constructor, from `adoptWindowAction()`, and from a watch on `phaseCyclesHandle` so a change from the slot menu relabels it.
- [x] Run `python scripts/run_unit_tests.py` behind the rule 6 banner; every suite passes, including `LayoutLintTests`.
- [x] Run `python scripts/run_screenshot_tests.py` once behind the banner, open the `EffectsStripComponent` and `OvertoneComponent` screenshots and check the slots against `docs/design-standard.md`; approve those two with `--approve EffectsStripComponent` and `--approve OvertoneComponent`, the only keys this plan expects to change.
- [x] Update the mirrors and `docs/structure.md` if a file moved.
- [x] Commit `feat(overtone): the remap preview stays in its frame and its window menu toggles Phase Cycles`, tick, update Status.
