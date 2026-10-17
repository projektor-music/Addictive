# Effects Polish 1 — Canvas Fixes

Fixes the canvas behaviours from the 2026-10-17 effects testing notes: the add menu's dismissal, empty node popups, cable deletion, the view buttons, the face title and the page's missing outline.

## Status

- **Finished 2026-10-17;** fxp-2-nodes-and-endpoints is now active.
- Order: **fxp-1-canvas-fixes** → fxp-2-nodes-and-endpoints → fxp-3-visualizers → fxp-4-editor-windows → fxp-5-standard-header → fxp-6-window-detach → fxp-7-modulation-display.
- Last completed: chapter 5.
- Next: none; unit tests pass except `UserSettingsManager`'s standalone-qwerty default, which reads this machine's persisted settings.
- Drift: none; written against `03d090b`.

## Settled decisions

- The add menu closes on any press outside it, including one on the canvas that opened it (TODO 2026-10-17).
- A node opens its popup only when it carries a cable, on hover and from the keyboard alike (TODO 2026-10-17).
- Alt+left-click on a cable deletes it, because conventions give Alt the alternative action (TODO 2026-10-17 asked conventions to pick the key).
- While Alt is held, the cable under the pointer draws in the delete-highlight colour, so the target is visible before the click.
- The 100% button goes; Fit stays as the only view button, in the amp envelope's Fit button style and glyph (TODO 2026-10-17).
- A face's header title is the instance name alone, "Compressor 1" (TODO 2026-10-17).
- The EQ curve editor's band menu gets the same dismissal fix, since it opens through the same broken call.
- The canvas sits inside the Effects tab panel's outline, so the page shows the same 1 px border as the other three tabs (TODO 2026-10-17, later testing).

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/Interactive/MenuListComponent.h` / `.cpp` | `showAt()`, and the watcher spares only the opening point. |
| `src/Effects/Canvas/EffectsCanvasComponent.h` / `.cpp` | `showAt()`, popup gating, Alt+click delete, Fit button only. |
| `src/Effects/Eq/EqCurveEditorComponent.cpp` | `showAt()`. |
| `src/Effects/Canvas/NodePopupComponent.h` / `.cpp` | No empty label; `onEmptied`. |
| `src/Effects/Canvas/CableLayerComponent.h` / `.cpp` | `cableAt()`, delete highlight. |
| `src/Effects/Canvas/EffectsCanvasConfig.h` | Fit button and delete-highlight fields replace the view-button fields. |
| `src/Effects/Canvas/EffectFaceComponent.cpp` | Title without mode. |
| `src/PluginEditor.cpp` | Canvas inset by the panel's outline. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | Keys and entries below. |
| `src/Manual/ManualAnchors.h` / `.cpp` | `effectsCanvasReset` removed. |
| `res/manual/effects.md` | Sections below. |
| `docs/conventions.md`, `docs/human-documentation/src/...` | Chapter 5. |

---

## Chapter 1 — The add menu closes on an outside click

The watcher spares the whole anchor from dismissal, and the add menu's anchor is the whole canvas, so no canvas click can close it.

Not testable: dismissal arrives through the desktop's global mouse listener, which a headless test cannot drive.

### Declaration — added to `MenuListComponent` (public)

```cpp
/**
    Opens the list as a context menu at `localPoint` in `within`'s coordinates.

    Unlike showFor(), a press anywhere outside the list dismisses it, on `within` included, except
    on `localPoint` itself, so the press that opened it does not close it again.

    @returns whether the list opened; false in the same cases as showFor().
*/
bool showAt(juce::Component& within, juce::Point<int> localPoint);
```

### Declaration — added to `MenuListComponent` (private)

```cpp
// Set by showAt(): the one screen pixel a press may land on without dismissing, in place of the whole anchor.
std::optional<juce::Rectangle<int>> contextPointOnScreen;
```

- [x] Add `showAt()`: call `showFor(within, juce::Rectangle<int>(1, 1).withPosition(localPoint))`, and on success set `contextPointOnScreen` to the 1×1 rectangle at `within.localPointToGlobal(localPoint)`.
- [x] Reset `contextPointOnScreen` at the top of `showFor()` and in `hide()`.
- [x] In `OutsideClickWatcher::mouseDown()`, replace the anchor check with one against `contextPointOnScreen` when set, else `anchorComponent->getScreenBounds()` as today.
- [x] `EffectsCanvasComponent::showAddMenu()`: `addMenu->showAt(*this, screenPoint.toInt())`.
- [x] `EqCurveEditorComponent.cpp:322`: `bandMenu->showAt(*this, where)`.
- [x] Commit.

## Chapter 2 — A node popup only opens over cables

An empty node opened a popup reading "No cables", which says nothing the node's own look does not.

Not testable: hover timing and popup placement are verified by eye.

### Declaration — `EffectsCanvasComponent` (private), replacing `void openNodePopup(...)`

```cpp
/** Opens `node`'s popup beside it, replacing any open one; refuses and returns false when the node carries no cable. */
bool openNodePopup(EffectsPatch::NodeRef node, bool isOutput);
```

### Declaration — `NodePopupComponent` (public), added

```cpp
/** Fired from a watcher tick when the node's last cable goes, so the owner can close this popup; never fired during construction. */
std::function<void()> onEmptied;
```

- [x] `openNodePopup()`: return false before closing anything when `context.patch.getCablesAt(node, isOutput)` is empty; return true at the end.
- [x] In `openNodePopup()`, wire `onEmptied` to a `juce::MessageManager::callAsync` holding a `SafePointer` to the canvas and the node's slot, which reads `popupFromKeyboard`, calls `closeNodePopup()`, and calls `focusFace(slot)` when it was a keyboard popup.
- [x] `openKeyboardNodePopup()`: when `openNodePopup()` returns false, call `showToastOnFace("No cables on this node", node.slot)` and return before the reparenting.
- [x] `NodePopupComponent`: delete `emptyLabel`, its construction, its `setVisible` and its branch in `resized()`.
- [x] `getPreferredHeight()`: `getContentTop() + (int) rows.size() * config.getRowHeight() + getContentTop()`; its doc becomes "How tall the rows need: rowHeight per cable."
- [x] End of `rebuildRows()`: when `rows` is empty and `onEmptied` is set, call it through a stack copy.
- [x] Commit.

## Chapter 3 — Alt+click deletes a cable

Cables could only be deleted from the node popup's delete icon.

Not testable: cable hit-testing is geometry, verified by eye.

### Declaration — `CableLayerComponent` (public), added

```cpp
/** The cable whose drawn path passes nearest `screenPoint`, within cableHitTolerance px; nullopt when none does. */
[[nodiscard]] std::optional<int> cableAt(juce::Point<float> screenPoint) const;

/** Draws cable `index` in the delete-highlight colour, or none for nullopt; repaints only on a change. */
void setDeleteHighlight(std::optional<int> index);
```

### Declaration — `CableLayerComponent` (private), added

```cpp
static constexpr float cableHitTolerance = 6.0f;

/** Cable `index`'s two node centres in screen space, or nullopt when either face is missing. */
[[nodiscard]] std::optional<std::pair<juce::Point<float>, juce::Point<float>>> cableEnds(int index) const;

std::optional<int> deleteHighlight;
```

### Declaration — `EffectsCanvasComponent` (public), added

```cpp
/** Re-evaluates the Alt delete highlight under the pointer when Alt is pressed or released. */
void modifierKeysChanged(const juce::ModifierKeys& modifiers) override;
```

### Declaration — `EffectsCanvasComponent` (private), added

```cpp
/** Highlights the cable under `screenPoint` while `altDown`, and clears the highlight otherwise. */
void updateDeleteHighlight(juce::Point<float> screenPoint, bool altDown);
```

### Declaration — `EffectsCanvasConfig`, added after `cableSoloedKey`

```cpp
ConfigKeys::StateColorType cableDeleteKey;   // getter getCableDeleteKey(); "The cable Alt+click would delete."
```

- [x] Add `cableDeleteKey` to the constructor, getter, `describeFields()` and members, in that position.
- [x] Add `EffectsCanvas_CableDelete` to `ConfigKeys::StateColorType` beside the other `EffectsCanvas_` keys, registered as `StateColorConfig(ColorManager::Text_main)`, and pass it in the `EffectsCanvas` entry.
- [x] Factor `cableEnds()` out of `paint()`'s loop, and have both `paint()` and `cableAt()` use it.
- [x] `cableAt()`: for each cable build `cablePath()`, take `path.getNearestPoint(screenPoint, nearest)`, and return the index with the smallest `nearest.getDistanceFrom(screenPoint)` at or under `cableHitTolerance`.
- [x] `paint()`: the cable equal to `deleteHighlight` takes `config.getCableDeleteKey()` ahead of the solo and silenced keys.
- [x] `EffectsCanvasComponent::mouseDown()`, on the canvas's own event, before the popup-menu branch: when `e.mods.isAltDown() && e.mods.isLeftButtonDown()` and `cableLayer->cableAt(point)` hits, call `context.patch.disconnect(*hit)`, clear the highlight, set `drag = Drag::None` and return.
- [x] `mouseMove()` and `modifierKeysChanged()` call `updateDeleteHighlight()` with the pointer position and `isAltDown()`; `mouseDown()` clears it.
- [x] Commit.

## Chapter 4 — One Fit button, the title without the mode, and the page outline

The canvas carried text Fit and 100% buttons unlike any other view button in the plugin, and it covered its tab panel's outline.

Not testable: a button's look and placement are verified by eye.

### Declaration — `EffectsCanvasConfig`, replacing `viewButtonKey`, `viewButtonWidth`, `viewButtonHeight`

```cpp
ConfigKeys::ButtonIconType fitButtonKey;   // getter getFitButtonKey(); "The Fit button, in the amp envelope's Fit style."
int fitButtonSize;                         // getter getFitButtonSize(); "The Fit button's side, margin included."
```

- [x] Constructor order becomes `faceKey, nodePopupKey, addMenuKey, fitButtonKey, backgroundKey, cableKey, cableSilencedKey, cableSoloedKey, cableDeleteKey, marqueeKey, toastKey, cableWidth, fitButtonSize, fitMargin, toastMs`; update getters, `describeFields()` and members to match.
- [x] `ConfigKeys::ButtonIconType`: add `EffectsCanvasButtonIcon` ("The canvas's Fit button"); `ConfigKeys::ButtonTextType`: delete `EffectsCanvasViewButton` and its `buttonTextConfigs` entry.
- [x] Add `EffectsCanvasButtonIcon_Background` (`Background_2`), `EffectsCanvasButtonIcon_Icon` (`Foreground_2`), `EffectsCanvasButtonIcon_Outline` (`Foreground_2`) state colours and `EffectsCanvasButtonIcon_Margin` as `EdgeConfig(3)`, the amp envelope's values under the canvas's own keys.
- [x] Register `EffectsCanvasButtonIcon` as `ButtonIconConfig(EffectsCanvasButtonIcon_Background, EffectsCanvasButtonIcon_Outline, EffectsCanvasButtonIcon_Icon, FontManager::Icon, 12, 1.0f, 3.0f, std::nullopt, std::nullopt, EffectsCanvasButtonIcon_Margin)`.
- [x] The `EffectsCanvas` entry passes `EffectsCanvasButtonIcon` and `27` (the amp envelope's `fitButtonSize`) in the new positions.
- [x] Canvas: `fitButton` becomes `std::unique_ptr<ButtonIconComponent>` built with glyph `0xE626` (a named `iconFrameCorners` constant) and title "Fit"; delete `resetButton`, `resetZoom()` and the `viewButtonInset` constant.
- [x] `resized()`: `fitButton->setBounds(getWidth() - size, 0, size, size)`, its margin giving the inset as the amp envelope's does.
- [x] `syncFacesWithPatch()` and `getNavigationChildren()` drop `resetButton`; the class doc and `getNavigationChildren()` doc say "then the Fit button".
- [x] Delete `ManualAnchors::effectsCanvasReset` from `ManualAnchors.h` and `ManualAnchors.cpp`.
- [x] `EffectFaceComponent::refreshFromState()`: the title is `EffectConfigs::instanceName(slot)`; drop the mode lookup and drop `EffectConfigs::modeID` from the constructor's watch list.
- [x] `AddictiveAudioProcessorEditor::layoutTabArea()`: the canvas bounds become `effectPanel->getLocalBounds().withTop(effectPanel->getContentTop()).reduced(effectPanel->getOutlineWidth())`.
- [ ] Commit.

## Chapter 5 — Manual, docs and verification

- [x] `res/manual/effects.md`: delete the "100%" section; the Canvas section's Expert band gains "Hold Alt and click a cable to delete it."; the Effect Face Beginner band says "its name" instead of "its name and mode"; the Node Popup section drops any sentence about an empty popup.
- [x] `docs/conventions.md`, Usability section: "Alt+left-click on a cable deletes it, since Alt is the alternative action (settled 2026-10-17)."
- [x] Append one sentence per decision above to the mirrored docs of `MenuListComponent`, `EffectsCanvasComponent`, `CableLayerComponent` and `NodePopupComponent` under `docs/human-documentation/src/`, without reading them.
- [x] `python scripts/check_comments.py` reports 0 findings.
- [x] `python scripts/run_unit_tests.py` passes.
- [x] `python scripts/run_screenshot_tests.py` once; approve `EffectsCanvas` if only the Fit button and titles changed.
- [x] Commit, tick, and set Status to finished with fxp-2 active.
