# Effects Polish 5 — Standard Header

Gives the OvertoneGenerator, its Remap slot, the modulation panel, the LFO and Mod Wheel cards and the effect faces one header look, modelled on the OvertoneGenerator's close and minimize buttons.

## Status

- **Finished 2026-10-17;** fxp-6-window-detach is now active.
- Order: fxp-1-canvas-fixes → fxp-2-nodes-and-endpoints → fxp-3-visualizers → fxp-4-editor-windows → **fxp-5-standard-header** → fxp-6-window-detach → fxp-7-modulation-display.
- Last completed: chapter 5.
- Next: none; unit tests pass except `UserSettingsManager`'s standalone-qwerty default, which reads this machine's persisted settings; `EffectsStripComponent` needed no re-approval.
- Drift: `ButtonTextComponent` takes a `std::string` label, so the pop-out and power glyphs pass through `toStdString()`.

## Settled decisions

- The manual button sits left of the menu button in every preset browser, the main window's included, which otherwise keeps its look (TODO 2026-10-17).
- A header-hosted preset browser's arrows, menu and manual buttons are the close button's size and margin: square at the header's height, flush, no margin; its dropdown fills the strip's height with no margin either (TODO 2026-10-17).
- Every listed header is 20 px, the OvertoneGenerator's height; the cards keep their outer size (2026-10-17 question round).
- Every header button uses the close button's colours, 2 px outline and 4 px rounding, but each keeps its own config key (TODO 2026-10-17).
- The pop-out button draws Phosphor's arrow-square-out glyph, the common "open in new window" symbol, on the effect face, the LFO header and the insert slot's preview (2026-10-17 question round).
- The LFO's pop-out moves from its graph corner into its header (TODO 2026-10-17).
- Effect bypass is a square latching button with Phosphor's power glyph, still modulatable (2026-10-17 question round).
- The Remap slot's Vol / Phs / Rat target toggles take the header button style at their existing 28 px width.
- The face's bypass width is the header's height, so it is no longer authored.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Units/PresetBrowserComponent.h` / `.cpp` | Manual left of menu. |
| `src/Graphics/Components/General/HeaderComponent.h` / `.cpp` | Pop-out glyph, title, `getPopOutButton()`. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | Keys and entries below. |
| `src/Effects/Canvas/EffectFaceConfig.h`, `EffectFaceComponent.cpp` | Power-glyph bypass, `bypassWidth` removed. |
| `src/Generate/Overtone/Units/InsertSlotComponent.cpp` | Pop-out glyph. |
| `src/Modulation/Lfo/LfoComponent.h` / `.cpp`, `LfoConfig.h` | Pop-out in the header. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | `LfoConfig` case. |
| `res/manual/effects.md`, `lfo.md`, `preset-browser.md` | Sentences below. |
| `docs/conventions.md`, `docs/human-documentation/src/...` | Chapter 5. |

---

## Chapter 1 — Manual left of menu

The menu button now ends every browser, matching where the close button ends every header.

Not testable: a position, verified by eye.

- [x] `PresetBrowserComponent::resized()`: carve `menuButton` off the right first, then `manualButton`.
- [x] `getManualButton()`'s doc: "The manual button left of the menu button, or nullptr when the config names none."
- [x] Commit.

## Chapter 2 — The header-hosted browser fills its strip

Its buttons were 16 px with 3 px margins inside a 2 px inset, where close and minimize are 20 px and flush.

Not testable: sizes are verified by eye.

- [x] `ConfigKeys::ButtonIconType`: add `PresetBrowserButtonIconMain` ("The main window's preset browser buttons"); `MenuDropdownType`: add `PresetBrowserMenuDropdownMain` ("The main window's preset-name dropdown").
- [x] Register `PresetBrowserButtonIconMain` with the current `PresetBrowserButtonIcon` arguments, then drop `PresetBrowserButtonIcon_Margin` from `PresetBrowserButtonIcon`'s entry.
- [x] Register `PresetBrowserMenuDropdownMain` with the current `PresetBrowserMenuDropdown` arguments, then pass `std::nullopt` as `PresetBrowserMenuDropdown`'s margin.
- [x] `PresetBrowserComponent` entry: margin `std::nullopt`; delete the `PresetBrowserComponent_Margin` key and its edge entry.
- [x] `PresetBrowserComponentMain` entry: `PresetBrowserButtonIconMain` and `PresetBrowserMenuDropdownMain`.
- [x] Commit.

## Chapter 3 — One header height and one button style

The card headers were 18 px with 11 px text buttons, a different family from the OvertoneGenerator's.

Not testable: sizes and colours are verified by eye.

### Declaration — `HeaderComponent` (public), added

```cpp
/** The pop-out button, or nullptr when the config declares none; an owner may re-anchor it. */
[[nodiscard]] ButtonTextComponent* getPopOutButton() const noexcept { return popOutButton.get(); }
```

### Declaration — `EffectFaceConfig`, `bypassWidth` removed

Constructor order becomes `panelKey, knobKey, knobLabelKey, bypassKey, nodeInputKey, nodeOutputKey, nodeHoverKey, selectionKey, visualizerBackgroundKey, visualizerTraceKey, visualizerGridKey, visualizerTextKey, faceWidth, faceHeight, visualizerHeight, knobLabelHeight, nodeRadius, nodeGap, selectionWidth`.

- [x] `ConfigKeys::ButtonTextType`: add `PopOutButton` ("A header's pop-out button"), registered as `ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text, FontManager::Icon, 14, 2.0f, 4.0f)`.
- [x] `EffectFaceBypassButton` becomes `ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text, FontManager::Icon, 14, 2.0f, 4.0f, true)`.
- [x] `InsertSlotToggleButton` becomes `ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text, FontManager::Small, 14, 2.0f, 4.0f, true)`.
- [x] `InsertSlotHeader`: close `CloseButton`, height `20`; `EffectFaceHeader`: close `CloseButton`, pop-out `PopOutButton`, height `20`; `LfoHeader`: pop-out `PopOutButton`, height `20`; `ModWheelHeader`: height `20`.
- [x] Delete the `InsertSlotCloseButton` key and entry, and rewrite the stale header comments above those entries to one sentence each.
- [x] `HeaderComponent`: the pop-out label is the glyph `0xE5DE` (an `iconPopOut` constant), titled "Pop Out"; replace the "No config declares one as of 2026-09-10" comment with one naming the effect face and the LFO.
- [x] `EffectFaceComponent`: the bypass label is the glyph `0xE3DA` (an `iconPower` constant), titled "Bypass", and its accessory width is `strip->getHeaderHeight()`; drop `bypassWidth` from `EffectFaceConfig` and the `EffectFace` entry.
- [x] `InsertSlotComponent.cpp`: `iconExpand` becomes `iconPopOut = 0xE5DE`.
- [x] Commit.

## Chapter 4 — The LFO pops out from its header

The LFO's pop-out sat on its graph's corner, the only pop-out outside a header.

Not testable: a position, verified by eye.

### Declaration — `LfoConfig`, `popOutButtonKey` and `popOutButtonWidth` removed

```cpp
LfoConfig(ConfigKeys::PanelType panelKey, ConfigKeys::CurveEditorType editorKey,
          ConfigKeys::MenuDropdownType menuKey, ConfigKeys::TextLabelDraggableType rateFieldKey,
          int controlRowHeight, int controlRowGap,
          std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
          std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt,
          ConfigKeys::TextLabelStaticType labelKey = ConfigKeys::LfoTextLabelStatic, int labelHeight = 0);
```

- [x] Remove both fields' parameters, getters, `describeFields()` entries, members and `@param` lines; the `Lfo` entry becomes `LfoConfig(LfoPanel, LfoCurveEditor, LfoMenuDropdown, LfoTextLabelDraggable, 22, 4, 320, 209, LfoCard_Padding, LfoTextLabelStatic, 11)`.
- [x] Delete `LfoButtonIcon`, its config entry, `LfoButtonIcon_Background`, `_Outline`, `_Icon` and `LfoButtonIcon_Margin`.
- [x] `LfoComponent`: delete `popOutButton`, its construction and its `resized()` block; the constructor sets `getHeader()->onPopOut` to `togglePopOut()` and re-anchors `getPopOutButton()` to `ManualAnchors::lfoPopOut`.
- [x] The class doc says "a pop-out button in its header" in place of "on the graph".
- [x] `ConfigFactoryTests`' `LfoConfig` case drops `getPopOutButtonKey()` and `getPopOutButtonWidth()`.
- [x] Commit.

## Chapter 5 — Manual, docs and verification

- [x] `res/manual/effects.md`: the Effect Face Expert band says "press the header's pop-out button"; the Bypass section names the power button.
- [x] `res/manual/lfo.md`: the Pop Out section places the button in the card's header.
- [x] `res/manual/preset-browser.md`: wherever the manual button's position is described, it sits left of the menu button.
- [x] `docs/conventions.md`, a new subsection "One header look (settled 2026-10-17)": every component header is 20 px; its buttons are squares at the header's height, flush, in the close button's colours, outline and rounding, each under its own key; a header-hosted preset browser fills the strip with no margin; the main window's browser keeps its own look.
- [x] Append one sentence per decision above to the mirrored docs of `PresetBrowserComponent`, `HeaderComponent`, `EffectFaceComponent`, `LfoComponent` and `LfoConfig` under `docs/human-documentation/src/`, without reading them.
- [x] `python scripts/check_comments.py` reports 0 findings.
- [x] `python scripts/run_unit_tests.py` passes.
- [x] `python scripts/run_screenshot_tests.py` once; approve `OvertoneComponent`, `EffectsStripComponent` and `EffectsCanvas` if only the headers changed.
- [x] Commit, tick, and set Status to finished with fxp-6 active.
