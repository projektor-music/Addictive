# u2 — Unfed rows, silent channels and one-voice detune lock; the voice count drags

Plan 2 of the set u1..u8, run in order u1 → u8.

## Status

- Finished: chapters 1–4 done (90fc877, bee942f, f116986, de49cc9).
- Drift: the Unison band's existing "click the count box to set how many" was rewritten rather than added to, since it no longer held.

## Decisions

- Disabled means dimmed to 40 % and locked against the mouse, as the Chorus's Voices menu outside Multi already is (developer, 2026-12-06); *rejected:* dimmed but still editable.
- A matrix row is disabled while no held generator is cabled into its slot (developer).
- An output column is disabled while its channel is silent under mute and solo, by the same rule `MixerEngine::channelSounds` applies to the audio (developer).
- A cell is disabled when its row or its column is, and a disabled channel's column label turns grey like an unfed row's label.
- A row's divider arrow dims with its row.
- An output cell's detune knob is disabled while its voice count is 1 (developer).
- The voice count box keeps its look, changes the count when dragged up or down, and still opens the unison popup on a plain click (developer).
- The mute and solo toggles' own state drives the dimming, as it drives the strips' toggles, so a modulated mute is not shown.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h/.cpp` | `onPlainClick` |
| `src/Mix/UI/MixMatrixConfig.h` | `countFieldKey`, `disabledOpacity` |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | `MatrixCellCountField`, the new values |
| `src/Mix/UI/MatrixCellComponent.h/.cpp` | count field, `setLocked()`, detune lock |
| `src/Mix/UI/MixMatrixComponent.h/.cpp` | `setSlotFedQuery()`, watches, `refreshEnablement()` |
| `src/PluginEditor.cpp` | calls `setSlotFedQuery()` |
| `docs/conventions.md` | one convention |
| `res/manual/mix.md` | two sentences |

## 1. A plain click on a draggable field

A field that is dragged for its value can still carry a click action of its owner's.

- [x] `TextLabelDraggableComponent.h` gains, public:

  ```cpp
  /** Called on a single left click that neither moved the value nor began a modulation gesture; unset does nothing. */
  std::function<void()> onPlainClick;
  ```

- [x] A private `bool plainPress = false;` is set in the existing `onMouseDown` lambda, before `handleParameterPopupClick(e)`, to `! e.mods.isPopupMenu() && ! e.mods.isAnyModifierKeyDown() && e.getNumberOfClicks() == 1 && ! isArmedForModulation()`.
- [x] In the `onClick` lambda, the early `if (!dragging) return;` becomes `if (! dragging) { if (plainPress && onPlainClick) onPlainClick(); return; }`, with `onPlainClick` copied to a local before the call, as `BaseInteractiveComponent::mouseUp` does for a handler that may destroy the component.
- [x] Not testable: a mouse gesture (testing rule 2).
- [x] Commit `feat(ui): a draggable field can take a plain click`.

## 2. The cells

Each cell can be locked, the detune knob locks at one voice, and the count box becomes a draggable field.

- [x] `MixMatrixConfig` gains, after `arrowHeight`, `ConfigKeys::TextLabelDraggableType countFieldKey` ("Key for an output cell's draggable voice count.") and `float disabledOpacity` ("The alpha of a disabled cell, label arrow or knob."), with members, getters `getCountFieldKey()` and `getDisabledOpacity()`, and `describeFields()` rows.
- [x] `ConfigKeys::TextLabelDraggableType` gains `MatrixCellCountField`; `ConfigFactory.cpp` registers it as `TextLabelDraggableConfig(MatrixCellButton_Background, MatrixCellButton_Outline, MatrixCellButton_Text, FontManager::Mono, 10, 1.0f, 0.005f)`, so it looks like the button it replaces, and appends `MatrixCellCountField, 0.4f` to the matrix config.
- [x] `MatrixCellComponent.h` gains, public:

  ```cpp
  /** Dims the cell to the config's disabled opacity and stops it taking the mouse, or undoes both. */
  void setLocked(bool locked);
  ```

- [x] And private, before `detuneEditable`:

  ```cpp
  // Output cells only, the editable declared first so it outlives the field bound to it.
  std::unique_ptr<DomainStateEditableParameter> countEditable;
  std::unique_ptr<TextLabelDraggableComponent> countField;
  ```

- [x] `secondary` is built for modulation cells only; an output cell builds `countEditable` as `DomainStateEditableParameter(domainState, watcher, unisonHandle, cell, "Count", ParameterFormats::Unit::Normalised, 0, MixConfigs::unisonCountLane)` with `setDisplayRange({ 1.0f, (float) Constants::maxUnisonCount })`, `setWholeNumbers(true)` and `setTextFormatter([](const float count) { return "x" + juce::String(juce::roundToInt(count)); })`.
- [x] `countField` is a `TextLabelDraggableComponent(config.getCountFieldKey(), *countEditable)` anchored `ManualAnchors::mixUnison`, with `onPlainClick = [this] { openSecondary(); }`.
- [x] `refreshCount()` no longer sets a label; it sets the detune knob's `setEnabled(count > 1)`, its alpha to 1 or `config.getDisabledOpacity()`, and `setInterceptsMouseClicks(count > 1, count > 1)`, with the comment "One voice has nothing to detune."
- [x] `setLocked()` calls `setEnabled(! locked)`, `setAlpha(locked ? config.getDisabledOpacity() : 1.0f)` and `setInterceptsMouseClicks(! locked, ! locked)`, the last because these children handle the mouse without checking `isEnabled()`.
- [x] `resized()` and `getSecondaryScreenBounds()` use `countField` where `secondary` is null.
- [x] Not testable: widget state and look (testing rule 2).
- [x] Commit `feat(mix): the voice count drags, and detune locks at one voice`.

## 3. The grid

The grid works out which rows and columns are silent and locks their cells.

- [x] `MixMatrixComponent.h`: the public `isSlotFed` member becomes private, and a public setter replaces it:

  ```cpp
  /** Sets whether a held generator is cabled into a slot, unset reading as fed, and applies it at once. */
  void setSlotFedQuery(std::function<bool(int slot)> query);
  ```

- [x] Private additions:

  ```cpp
  /** Locks every cell whose row has no input or whose output channel is silent, and repaints the labels and arrows. */
  void refreshEnablement();

  /** Whether output channel `channel` sounds under the mute and solo toggles, by MixerEngine::channelSounds. */
  [[nodiscard]] bool channelSounds(int channel) const;

  DomainStateRegistry::Handle muteHandle, soloHandle, rosterHandle;
  ```

- [x] The constructor resolves `MixConfigs::channelMuteID`, `MixConfigs::channelSoloID` and `DomainStateConfigs::generatorRosterID`, and the cable watch plus three new watches at `cableWatchDivisor` all call `refreshEnablement()`.
- [x] `refreshEnablement()` calls `cells[row][column]->setLocked(! fed(row) || (column >= Constants::matrixSlotCount && ! channelSounds(column - Constants::matrixSlotCount)))` for every cell, where `fed(row)` is `! isSlotFed || isSlotFed(row)`, then `repaint()`.
- [x] `channelSounds()` reads every channel's solo to find `anySolo`, then returns `MixerEngine::channelSounds(mute >= 0.5f, solo >= 0.5f, anySolo)` for `channel`.
- [x] `paint()`: a column label of the output half draws in `getEmptyLabelKey()` while its channel is silent, and a row's arrow draws at `getDisabledOpacity()` while its row is unfed.
- [x] `PluginEditor.cpp`: `mixTab->getMatrix().isSlotFed = …` becomes `mixTab->getMatrix().setSlotFedQuery(…)` with the same lambda.
- [x] Not testable: which cells dim is read off the screen, and `MixerEngine::channelSounds` already holds the rule (testing rule 2).
- [x] Commit `feat(mix): unfed rows and silent channels lock their cells`.

## Layout spec

- Nothing moves: the count field takes the count box's exact box (the cell's lower row less the detune knob and its 2 px gap, 37 × 18 at u1's 59 px column) and its font, colours and outline.
- A disabled cell, knob or arrow draws at 40 % alpha; a disabled label switches to Text_alt.
- Every rule in `docs/design-standard.md` was checked: state shows as a colour and an alpha rather than a hover, no text or outline changes size, and "x16" in Mono 10 fits 37 px unelided.

## 4. Docs and checks

- [x] `docs/conventions.md` "Usability & design practices": add a subsection `### A disabled control is dimmed and locked (settled 2026-12-06)` holding "A disabled control draws at 40 % opacity and ignores the mouse (developer); *rejected:* dimmed but still editable."
- [x] `res/manual/mix.md`, Send's Beginner band: add "A send is dimmed and locked while no generator feeds its row or while its channel is muted or soloed away."
- [x] `res/manual/mix.md`, Unison's Beginner band: add "Drag the voice count up or down to change it and click it to open the unison settings; the detune knob is locked at one voice."
- [x] Run `python scripts/run_unit_tests.py --filter LayoutLintTests` behind the banner; it passes.
- [x] Run `python scripts/run_screenshot_tests.py` behind the banner once, check MixTab against `docs/design-standard.md`, and approve it when only the dimmed cells changed.
- [x] Commit `docs: locked matrix cells and the draggable voice count`.
