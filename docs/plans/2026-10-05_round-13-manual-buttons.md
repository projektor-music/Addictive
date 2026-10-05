# Round 13 — Manual buttons live in the preset browser

⛔ **Do not start this plan until `2026-10-05_round-12-manual-scope.md` is finished.** Order: `round-10` → `round-11` → `round-12` → `round-13` → `round-14` → `round-15`.

Design: `docs/plugin-vision.md` §9 MAN11/MAN12 "Partly reversed 2026-10-05" and `docs/conventions.md` "Manual & preset system" — a preset browser carries a manual button right of its menu button; globally it toggles manual mode, in the two segment headers it opens the scoped manual.

## Status

- **Finished** 2026-10-05.
- Last completed: chapter 2.
- Next: nothing; `round-14` is active.
- Drift: `PresetBrowserMenuTests` found the menu button as the rightmost icon button, so it now finds it by its title.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Configs/Units/PresetBrowserConfig.h` | `manualButtonKey` |
| `src/Graphics/Configs/ConfigFactory.cpp` | both browser registrations, `ManualModeButtonIcon` and its margin |
| `src/Graphics/Configs/ConfigKeys.h` | two key comments |
| `src/Graphics/Units/PresetBrowserComponent.h/.cpp` | the manual button |
| `src/Graphics/Components/General/HeaderComponent.h/.cpp` | `setOpenManualHandler()` also wires the button |
| `src/PluginEditor.h/.cpp` | the editor-owned toggle is removed; the browser's button takes its place |
| `src/Manual/ManualAnchors.h/.cpp` | `presetBrowserManual` |
| `res/manual/preset-browser.md` | the `presetBrowser.manual` entry |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | the round-trip passes the new field |
| `docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md`, `.../Configs/Units/PresetBrowserConfig.md`, `.../General/HeaderComponent.md`, `src/PluginEditor.md` | updated |

## Shared rules for every chapter

- Run `python scripts/check_comments.py` before each commit; it must report 0 findings (comments avoid the words "chapter", "plan" and ".md").
- No new test file; `ManualCoverageTests` already fails on an unanchored element or an entry missing from `res/manual/`.

---

## 1. The browser builds a manual button its config names

The global toggle is an editor-owned `ButtonIconComponent` 28×28 with a 3px margin on every side and no strip behind it, while the menu button is a browser child with the browser's `Background_2` strip and a horizontal-only margin, which is why the two look different.

- [x] In `PresetBrowserConfig.h`, append a constructor parameter after `marginKey`, with its `@param`, member, getter and `describeFields()` row (`Fields::member("manualButtonKey", &PresetBrowserConfig::manualButtonKey)`):
  ```cpp
  std::optional<ConfigKeys::ButtonIconType> manualButtonKey = std::nullopt
  // @param manualButtonKey Key for the manual button right of the menu button, or std::nullopt for none.
  [[nodiscard]] std::optional<ConfigKeys::ButtonIconType> getManualButtonKey() const { return manualButtonKey; }
  ```
- [x] In `ConfigFactoryTests.cpp`'s `"PresetBrowserConfig"` case, pass `original.getManualButtonKey()` as the new last argument.
- [x] In `ManualAnchors.h` add `inline const juce::String presetBrowserManual { "presetBrowser.manual" };` after `presetBrowserMenu`, and add it to `ManualAnchors::all()` after `presetBrowserMenu`.
- [x] In `PresetBrowserComponent.h` add, public, after `onOpenManual`:
  ```cpp
  /** Fired when the manual button is clicked; never fired when the config names no manual button. */
  std::function<void()> onManualButtonClicked;

  /** The manual button right of the menu button, or nullptr when the config names none. */
  [[nodiscard]] ButtonIconComponent* getManualButton() const noexcept { return manualButton.get(); }
  ```
  and the member `std::unique_ptr<ButtonIconComponent> manualButton;` after `menuButton`.
- [x] In the constructor, after the menu button is built:
  ```cpp
  if (const auto manualKey = config.getManualButtonKey())
  {
      // Phosphor's "question" glyph.
      manualButton = std::make_unique<ButtonIconComponent>(*manualKey, juce::String::charToString((juce::juce_wchar) 0xE3E8));
      manualButton->setTitle("Manual");
      ManualAnchor::set(*manualButton, ManualAnchors::presetBrowserManual);

      // Opening or arming the manual changes the view, not the sound, so manual mode leaves it working.
      ManualAnchor::markChrome(*manualButton);
      addAndMakeVisible(manualButton.get());
      manualButton->onClick = [this] { if (onManualButtonClicked) onManualButtonClicked(); };
  }
  ```
- [x] In `resized()`, carve the manual button off the right before the menu button:
  ```cpp
  if (manualButton != nullptr)
      manualButton->setBounds(bounds.removeFromRight(side + manualButton->getTotalMarginWidth()));
  ```
- [x] In `HeaderComponent::setOpenManualHandler()`, assign `presetBrowser->onManualButtonClicked = handler;` before moving `handler` into `onOpenManual`, and change its doc comment to: `/** Offers a "Manual" entry in this header's preset menu and wires the preset browser's manual button, both calling `handler`; an empty function removes the entry. Does nothing without a preset browser. */`
- [x] In `ConfigFactory.cpp`:
  - `PresetBrowserComponent` becomes `PresetBrowserConfig(PresetBrowserComponent_Background, PresetBrowserButtonIcon, PresetBrowserMenuDropdown, 328, 28, PresetBrowserComponent_Margin, PresetBrowserButtonIcon)` — 28px wider so the dropdown keeps its width, and the button is the menu button's own style;
  - `PresetBrowserComponentMain` becomes `PresetBrowserConfig(PresetBrowserComponent_Background, PresetBrowserButtonIcon, PresetBrowserMenuDropdown, 500, 28, std::nullopt, ManualModeButtonIcon)`;
  - `ManualModeButtonIcon` becomes `ButtonIconConfig(ManualModeButtonIcon_Background, ManualModeButtonIcon_Outline, ManualModeButtonIcon_Icon, FontManager::Icon, 14, 2.0f, 4.0f, std::nullopt, std::nullopt, ManualModeButtonIcon_Margin, true)`;
  - `edgeConfigs.emplace(ManualModeButtonIcon_Margin, EdgeConfig(3, 0));` (the menu button's margin).
- [x] In `ConfigKeys.h`, the comment on `ManualModeButtonIcon` becomes `// The global preset browser's latching manual-mode toggle` and on `ManualModeButtonIcon_Margin` `// Spacing around the global preset browser's manual-mode toggle`.
- [x] Add to `res/manual/preset-browser.md`, after the Menu entry:
  ```markdown
  ## Manual {#presetBrowser.manual}

  ### Beginner

  Opens the manual for this part of the plugin; in the main header it switches manual mode on and off instead.

  ### Advanced

  *Advanced notes are still to be written.*

  ### Expert

  Open this part's manual beside the controls while you work on a patch, so you can try each idea as you read it.
  ```
- [x] Commit: `feat(manual): the preset browser carries a manual button`.

## 2. The editor uses the browser's button as the manual-mode toggle

- [x] In `PluginEditor.h`, delete the `manualModeButton` member and its comment.
- [x] In `PluginEditor.cpp`, replace the `manualModeButton = ...` block (glyph, title, anchor, chrome, onToggle) with:
  ```cpp
  // The global browser's manual button is the latching manual-mode toggle.
  auto& manualModeButton = *presetBrowser->getManualButton();
  manualModeButton.setTitle("Manual Mode");
  ManualAnchor::set(manualModeButton, ManualAnchors::headerManualMode);
  manualModeButton.onToggle = [this](bool on) { manualMode->setArmed(on); };
  ```
- [x] Delete `mainPanel->addAndMakeVisible(manualModeButton.get());`, remove `manualModeButton.get()` from the `headerRegion` list (the browser is not `Navigable`, so its buttons are collected as stops already), and change `onArmedChanged`'s first line to `presetBrowser->getManualButton()->setToggleState(armed, juce::dontSendNotification);`.
- [x] In `resized()`, delete the `manualModeButtonConfig` line and the `manualModeButton->setBounds(...)` line; the browser keeps the slot it already takes from the tab row's right.
- [x] Run `python scripts/run_unit_tests.py`; `ManualCoverageTests`, `ConfigFactoryTests` and `PresetBrowserMenuTests` must pass (the known order-dependent `UserSettingsManager` default case may fail only in the full run).
- [x] Update the mirrored docs of `PresetBrowserComponent`, `PresetBrowserConfig`, `HeaderComponent` and `PluginEditor` (one sentence each: the manual button moved into the browser so every header's manual button sits and looks the same).
- [x] Run `python scripts/run_screenshot_tests.py` once; when the only differences are the Overtone header's manual button and its narrower title space, approve them with `--approve`.
- [x] Commit: `feat(manual): segment headers open their manual from a button`.
- [x] Tick this plan's boxes, set Status to finished, and set `2026-10-05_round-14-manual-viewer-polish.md`'s Status to active, in the same commit.

Not testable beyond the existing coverage suite (layout and styling, rule 2).
