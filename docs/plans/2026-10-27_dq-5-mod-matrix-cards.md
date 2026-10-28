# Design quality 5 — half-width Mod Matrix cards

Fifth of six sequenced plans (dq-1 → dq-2 → dq-3 → dq-4 → dq-5 → dq-6); finished.

## Status

- **Last completed:** chapter 5; the plan is finished.
- **Next:** dq-6.
- **Drift:** a block's polarity toggle has its own `ModMatrixPolarityButton` key in the Main font, since the icon font has no "±"; rows scroll through `ViewportHorizontalComponent::mouseWheelMove()`, whose vertical-to-sideways remap `useMouseWheelMoveIfNeeded()` skips; no screenshot key shows the Mod Matrix, so its look is checked by hand.

## Settled decisions

- Strips are no longer grouped by modulator: no group labels, no accent bands, one gap between cards (developer, 2026-10-27; supersedes the 2026-10-24 grouping).
- Cards sit in creation order, which is the strip entry list's order, so a new card appears at the right end (developer).
- A card has two stages: its modulator list on top, its amount, bypass, delete and meter at the bottom (developer).
- The meter stays vertical, max at top, as a column at the left of the bottom stage (developer).
- A modulator block has a 1 px outline in its modulator's accent over a 12 % tint of it, and hovering it draws that assignment's range on the meter as a 50 % accent bar (developer).
- A small "+" card under the last block adds a modulator from a dropdown, at 0 depth, unipolar (developer).
- A "+" card right of the last card adds a parameter from a dropdown, as an empty card (developer; supersedes "rejected: a '+' strip that picks any parameter").
- A card disappears when its last modulator is removed, and a card added empty stays until a modulator is added and removed or the card is deleted (developer).
- Bypass and delete are equal buttons side by side, and so are polarity and remove (developer).
- The parameter name sits at the top of the card on up to two centred lines, since the header buttons moved to the bottom stage.
- Delete asks through `ConfirmPopupComponent` only when the card still has modulators.
- The add-parameter dropdown lists every real target with a live control or belonging to an occupied effect slot, without a card yet, in one folder per section.
- The wheel scrolls the card row from anywhere over the tab; a card's list takes the wheel only while it can still scroll that way.
- The amount field was missing wherever a target had assignments but no strip element; the tab now gives every assigned target an element.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/ModulationRouter.h/.cpp` | creation-order `orderedStrips()`, `addStrip()`, `ensureStripsForAssignments()`, `OrderedStrip::group` removed |
| `src/Modulation/Matrix/ModMatrixConfig.h` | rewritten field list below |
| `src/Modulation/Matrix/ModMatrixComponent.h/.cpp` | no groups, add-parameter card, wheel routing |
| `src/Modulation/Matrix/ModMatrixStripComponent.h/.cpp` | two-stage card |
| `src/Modulation/Matrix/ModMatrixBlockComponent.h/.cpp` | outlined block, equal buttons, hover |
| `src/Modulation/Matrix/ModMatrixAnalyzerComponent.h/.cpp` | highlight bar |
| `src/Modulation/Matrix/ModMatrixTargetMenu.h/.cpp` | new: the add-parameter menu |
| `src/Modulation/Modulatable.h/.cpp`, `src/Modulation/ModulationUiState.h/.cpp` | live-control registry |
| `src/PluginEditor.cpp` | hands the tab the effect-slot occupancy |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | new and removed keys |
| `src/Manual/ManualAnchors.h`, `res/manual/mod-matrix.md` | two new anchors and entries |
| `src/Tests/UnitTests/ModulationRouterTests.cpp`, `ModulationGestureTests.cpp` | order, empty card and wheel cases, written first |
| `docs/plugin-vision.md` | §4.4 bullets revised |
| `docs/glossary.md`, `docs/structure.md` | card vocabulary, new file |
| `docs/human-documentation/src/...` | mirrors of every touched file (write-only) |

## Layout spec

Default size; every number is a `ModMatrixConfig` field or a fixed child size.

| Element | Box | Content |
|---|---|---|
| Tab content inset | 8 on every side | |
| Card | 100 × (tab height − 16 − scrollbar when shown), 8 apart | 1 px outline, 4 px inset (outline included) |
| Name | 92 × 28 at card top + 4 | Main 12, centred, up to 2 lines, `Text_main` |
| Modulator list | 92 × rest, 3 below the name | scrolls vertically |
| Block | 92 × 47, 3 apart | 1 px accent outline, 12 % accent fill, padding 5 left/right, 4 top/bottom |
| Block row 1 | name 61 × 18, gap 3, remove 18 × 18 | name in `Text_main`, Main 12 |
| Block row 2 (3 below row 1) | depth 61 × 18, gap 3, polarity 18 × 18 | |
| Add-modulator card | 92 × 18, 3 under the last block | "+", 1 px `Foreground_2` outline, square |
| Divider | 92 × 1, 3 below the list | strip outline colour |
| Bottom stage | 92 × 53, 3 below the divider, 4 above the card bottom | |
| Meter | 10 × 53 at the stage's left | max at top |
| Amount label | 79 × 14, 3 right of the meter | "Amount", Main 12, centred |
| Amount field | 79 × 18 under the label | |
| Bypass, Delete | 38 × 18 each, 3 apart, 3 under the field | square, 1 px outline, power and cross glyphs |
| Add-parameter card | 24 × 24, 8 right of the last card, top aligned with the cards | "+", square |

Budget at the minimum tab height (200): card 184 tall leaves the list 85, which shows one block, the add-modulator card and a scrollbar.

---

## 1. Router: creation order and empty cards

The strip list becomes the card order, and a card can exist before it has a modulator.

- [x] `ModulationRouterTests.cpp`, written first: cards come back in strip-element order whatever the targets' numbers; `addStrip(X)` yields an empty card for X; adding then removing a modulator on X removes X's card; `ensureStripsForAssignments()` gives an element to an assigned target that had none.
- [x] `ModulationRouter.h`: delete `OrderedStrip::group`; replace `orderedStrips(const std::vector<ModulationSourceId>&)`'s contract with "Every card in the Mod Matrix's order, which is strip-element order, each with its assignments in `barOrder`; a target with assignments but no element is not listed until ensureStripsForAssignments() runs."
- [x] Add public:
  ```cpp
  /** Appends an empty card for `target` unless it already has one. */
  void addStrip(ModTarget target);

  /** Appends an element for every assigned target that has none, in assignment order; a no-op when every one has. */
  void ensureStripsForAssignments();
  ```
- [x] `orderedStrips()`: walk the strip entry's active elements in order, build one `OrderedStrip` per element with its `assignmentIndices` sorted by `rankOf(source)` then index, and drop the group sort.
- [x] `addStrip()` calls the private `appendStrip()` when `findStrip(target) < 0`; `ensureStripsForAssignments()` calls `addStrip()` for each assignment's target.
- [x] Run `python scripts/run_unit_tests.py --filter ModulationRouter`; it passes.
- [x] Commit `feat(modulation): Mod Matrix cards in creation order, empty cards allowed`.

## 2. Config and keys

The config loses the group fields and gains the two-stage card's.

- [x] `ModMatrixConfig` becomes:
  ```cpp
  ModMatrixConfig(ConfigKeys::ViewportHorizontalType viewportKey,
                  ConfigKeys::ViewportVerticalType bodyViewportKey,
                  ConfigKeys::TextLabelStaticType emptyLabelKey,
                  ConfigKeys::StateColorType stripBackgroundKey,
                  ConfigKeys::StateColorType stripOutlineKey,
                  ConfigKeys::TextLabelStaticType stripNameKey,
                  ConfigKeys::ButtonTextType bypassKey,
                  ConfigKeys::ButtonIconType deleteKey,
                  ConfigKeys::TextLabelStaticType amountLabelKey,
                  ConfigKeys::TextLabelDraggableType amountFieldKey,
                  ConfigKeys::TextLabelStaticType blockNameKey,
                  ConfigKeys::TextLabelDraggableType blockDepthKey,
                  ConfigKeys::ButtonTextType blockPolarityKey,
                  ConfigKeys::ButtonIconType blockRemoveKey,
                  ConfigKeys::EdgeType blockPaddingKey,
                  ConfigKeys::MenuDropdownType addMenuKey,
                  ConfigKeys::StateColorType analyzerBackgroundKey,
                  ConfigKeys::StateColorType analyzerBaseKey,
                  ConfigKeys::StateColorType analyzerLiveKey,
                  int contentInset, int stripWidth, int stripInset, int nameHeight, int sectionGap,
                  int blockHeight, int blockGap, int controlHeight, int labelHeight, int addCardHeight,
                  int addParameterSize, int bottomStageHeight, int analyzerWidth, float analyzerLineWidth,
                  float outlineWidth, float blockFillOpacity, float highlightOpacity, float bypassedAlpha);
  ```
  with one getter per field named `get<Field>()`, one `describeFields()` entry per field in this order (`FieldBounds::nonNegative()` on ints, `{ 0.0, 10.0 }` on widths, `{ 0.0, 1.0 }` on opacities), and an `@param` per field.
- [x] Delete keys `ModMatrixTextLabelStatic_Group` and `ModMatrixStrip_HeaderBackground` with their colour configs; add `ModMatrixTextLabelStatic_BlockName`, `ModMatrixTextLabelDraggable_Depth`, `ModMatrixCardButton` (ButtonText), `ModMatrixCardButtonIcon` (ButtonIcon), `ModMatrixBlock_Padding` (Edge, `EdgeConfig(4, 5, 4, 5)`), `ModMatrixAddMenuDropdown` (MenuDropdown) and their colour keys.
- [x] `ModMatrixTextLabelStatic_Name`: `TextLabelStaticConfig(ModMatrixTextLabelStatic_Name_Text, FontManager::Main, 12, false, juce::Justification::centred, std::nullopt, std::nullopt, ModMatrixTextLabelStatic_Margin, 2)`, with `ModMatrixTextLabelStatic_Margin` a new edge key holding `EdgeConfig(2, 0)`.
- [x] `ModMatrixTextLabelStatic_BlockName` takes `ModulationRowTextLabelStatic`'s values at text height 12; `ModMatrixTextLabelDraggable_Depth` takes `ModulationRowTextLabelDraggable`'s values at text height 12 with no margin; `ModMatrixTextLabelStatic_Amount` becomes text height 12, centred.
- [x] `ModMatrixCardButton` and `ModMatrixCardButtonIcon`: `HeaderButton_*` colours, 1 px outline, rounding 0, no margin; the ButtonText one latching.
- [x] `ModMatrixAddMenuDropdown`: `WaveformDisplayMenu_*` colours, Main 13, 1 px outline, rounding 0, justification centred, `MenuDropdown_Padding`.
- [x] `ModMatrix` values: `contentInset 8, stripWidth 100, stripInset 4, nameHeight 28, sectionGap 3, blockHeight 47, blockGap 3, controlHeight 18, labelHeight 14, addCardHeight 18, addParameterSize 24, bottomStageHeight 53, analyzerWidth 10, analyzerLineWidth 2.0f, outlineWidth 1.0f, blockFillOpacity 0.12f, highlightOpacity 0.5f, bypassedAlpha 0.45f`.
- [x] Commit `refactor(modulation): Mod Matrix config for two-stage cards`.

## 3. The two-stage card

Each card shows its name, its blocks with the add-modulator card, and its bottom stage.

- [x] `ModMatrixBlockComponent`: replace the accent strip with `BoxPainter::paint(g, getLocalBounds().toFloat(), accent.withAlpha(config.getBlockFillOpacity()), accent, config.getOutlineWidth(), 0.0f)`; padding comes from `config.getBlockPaddingKey()`; row 1 is name then remove, row 2 depth then polarity, both buttons `controlHeight` square; a click on the name focuses the modulator and a click on the block's background switches the depth reading.
- [x] Add to `ModMatrixBlockComponent` public: `/** Called with true when the pointer enters this block or any child, false when it leaves all of them. */ std::function<void(bool)> onHoverChanged;`, raised from `mouseEnter`/`mouseExit` received through `addMouseListener(this, true)` on itself, using `isMouseOver(true)`.
- [x] `ModMatrixAnalyzerComponent`: add `/** Draws `range`, normalised, as a bar in `colour`; an empty optional clears it. */ void setHighlight(std::optional<juce::Range<float>> range, juce::Colour colour);`, painted under the base and live lines across the meter's full width.
- [x] `ModMatrixStripComponent`: members become `nameLabel`, `body`, `blockList`, `blocks`, `addModulatorMenu` (`std::unique_ptr<MenuDropdownComponent>`), `analyzer`, `amountLabel`, `amountEditable`, `amountField`, `bypassToggle`, `deleteButton`, `deleteConfirm`; `closeAllButton` and `beginCloseAll()` become `deleteButton` and `beginDelete()`.
- [x] `ModMatrixStripComponent.h` adds:
  ```cpp
  /** Called with every wheel event the card's list does not use, so the tab can scroll its row. */
  std::function<void(const juce::MouseEvent&, const juce::MouseWheelDetails&)> onRowWheel;

  /** Hands `wheel` to onRowWheel. */
  void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

  /** The modulators not yet on this card, as menu nodes whose ids are source numbers. */
  [[nodiscard]] std::vector<MenuNode> addableModulators() const;

  /** The normalised range `index`'s assignment moves the target over, at the card's current amount. */
  [[nodiscard]] juce::Range<float> rangeOf(int assignmentIndex) const;
  ```
- [x] `rangeOf()`: `base = router.baseNormalised(target)`, `span = depth * strip amount`; bipolar gives `base ± span / 2`, unipolar gives `base` to `base + span`; both ends clamped to 0..1.
- [x] `resized()` follows the Layout spec exactly, top to bottom, through one-element `layoutRow()` calls for widgets and `setBounds()` for `body`, `analyzer` and the blocks.
- [x] `paint()`: `BoxPainter::paint()` the card with `stripBackgroundKey` and `stripOutlineKey`, then the 1 px divider.
- [x] The add-modulator menu's `onBeforeOpen` calls `setNodes(addableModulators())`, its `onSelect` calls `router.assign(source, target, 0.0f, false)`, and it is hidden when `addableModulators()` is empty.
- [x] `beginDelete()`: with no assignments it calls `router.removeAllAssignmentsOn(target)` at once; otherwise it raises the confirmation "Delete \"<label>\" and its modulators?" with confirm text "Delete".
- [x] Commit `feat(modulation): two-stage Mod Matrix cards`.

## 4. The tab: no groups, add-parameter card, wheel

The row loses its groups, gains its "+" card, and scrolls from anywhere.

- [x] `ModulationUiState.h`:
  ```cpp
  /** Records that `control` shows `target`; Modulatable::wireModulation() calls it. */
  void registerControl(const Modulatable* control, ModTarget target);

  /** Forgets `control`; Modulatable's destructor calls it. */
  void unregisterControl(const Modulatable* control);

  /** Every real target at least one live control shows, ascending. */
  [[nodiscard]] std::vector<ModTarget> getControlledTargets() const;
  ```
  stored as `std::map<const Modulatable*, ModTarget> controls;`.
- [x] Create `src/Modulation/Matrix/ModMatrixTargetMenu.h/.cpp`:
  ```cpp
  /** Builds the Mod Matrix's add-parameter menu. */
  class ModMatrixTargetMenu final
  {
  public:
      /**
          One folder per section, one leaf per real target that has a live control or belongs to a slot
          `isSlotOccupied` accepts, and has no card yet; a leaf's id is its target number.
      */
      [[nodiscard]] static std::vector<MenuNode> build(const ModulationUiState& state,
                                                       const std::function<bool(int slot)>& isSlotOccupied);

      /** The folder `target` is listed under: "Overtone Generator", "Amp Envelope", "LFO 1", "Insert <n>" or the effect's instance name. */
      [[nodiscard]] static juce::String sectionOf(ModTarget target);
  };
  ```
  where `sectionOf()` maps numbers below 48 to "Overtone Generator", below 64 to "Amp Envelope", below `Osc1_InsertBase` to "LFO 1", below `effectTargetBase` to "Insert " + (block + 1), and otherwise to `EffectConfigs::instanceName(slot)` for the slot whose `effectInstanceBase` range holds it.
- [x] `ModMatrixComponent.h`: delete `groupLabels`, `groupSpans` and `Content::paint`'s accent bands; add `std::function<bool(int slot)> isEffectSlotOccupied;` and `std::unique_ptr<MenuDropdownComponent> addParameterMenu;`.
- [x] `refreshFromState()` calls `state.getRouter().ensureStripsForAssignments()` before `orderedStrips()`.
- [x] `layoutContent()` places cards `stripWidth` wide and `contentInset` apart from `contentInset`, then the add-parameter card `addParameterSize` square at the next x and the cards' top.
- [x] The add-parameter menu's `onBeforeOpen` calls `setNodes(ModMatrixTargetMenu::build(state, isEffectSlotOccupied))`, and `onSelect` calls `router.addStrip((ModTarget) id.getIntValue())` and scrolls the row to its right end on the next rebuild.
- [x] Every card's `onRowWheel` calls `viewport->useMouseWheelMoveIfNeeded(event.getEventRelativeTo(viewport.get()), wheel)`, and `Content` overrides `mouseWheelMove` the same way.
- [x] `ModulationGestureTests.cpp`, written before the two wheel steps above: a tab six cards wide in a 300 px viewport scrolls right when a wheel event lands on a card's name label.
- [x] `PluginEditor.cpp`: set `modMatrix->isEffectSlotOccupied = [this](int slot) { return processor.getEffectsPatch().isOccupied(slot); };`.
- [x] The empty label reads "Nothing is modulated yet: press + or arm a modulator and drag a control."
- [x] Commit `feat(modulation): Mod Matrix row without groups, with an add-parameter card`.

## 5. Manual, vision and docs

The new controls are documented, and the vision records the redesign.

- [x] `ManualAnchors.h`: add `modMatrixAddModulator { "modMatrixStrip.addModulator" }` and `modMatrixAddParameter { "modMatrix.addParameter" }`, set them on the two menus, and rename the close-all entry's text to Delete in `res/manual/mod-matrix.md`.
- [x] `res/manual/mod-matrix.md`: an entry for each new anchor with all three bands, Beginner in one to three plain sentences and Advanced as the one-line placeholder.
- [x] `docs/plugin-vision.md` §4.4 implementation design: replace the grouping, fixed-width-row, add-from-strip-only and close-all bullets with the settled decisions above, each marked "(developer, 2026-10-27)" and naming the option it replaced.
- [x] `docs/glossary.md`: "Mod Matrix card" (the strip's on-screen name), "add-modulator card", "add-parameter card".
- [x] `docs/structure.md`: `ModMatrixTargetMenu`.
- [x] Run `python scripts/check_comments.py`, `python scripts/check_doc_links.py` and `python scripts/run_unit_tests.py`; all pass.
- [x] Run `python scripts/run_screenshot_tests.py --details` once, open every changed PNG, check it against `docs/design-standard.md`, fix what breaks it, then `--approve` the keys whose change this plan intended.
- [x] Commit `docs(modulation): the two-stage Mod Matrix card`.
