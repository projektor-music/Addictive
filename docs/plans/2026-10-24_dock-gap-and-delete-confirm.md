# Dock gap and delete confirmation

Two points from the 2026-10-24 testing notes: a 2px gap under the modulation assign bar, and preset
deletion as one menu entry confirmed in a popup.

## Status

- **FINISHED 2026-10-24:** chapters 1–3 committed (`97a68b9`, `3c0b544`, `db07b89`).
- **Verification:** screenshots all pass; unit suite passes except `UserSettingsManager`'s standalone default, which passes run alone and fails only in the full run.
- **Drift:** none; `new_file.py` is interactive, so the component pair was written by hand.

## Settled decisions

- The assign bar becomes 26px and the three modulator cards 204px (developer, 2026-10-24).
- The LFO and Mod Wheel cards follow the AHDSR card to 204, because the rack's arithmetic holds only while all three match.
- Delete is a single menu entry that opens a confirmation popup; the one-entry submenu is dropped as a strange usage pattern (developer, 2026-10-24).
- The popup is centred over the browser's window with the rest of that window dimmed, chosen over anchoring it under the browser (developer, 2026-10-24).
- The popup is a generic `ConfirmPopupComponent`, so any later destructive action reuses it.
- Enter confirms, Escape or a press on the dimmed backdrop cancels, and Tab is consumed while it is open.
- The popup covers the `NavigationHost` when there is one and the anchor's top-level component otherwise, the same rule `ParameterEditable::raiseParameterPopup()` uses.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Util/Constants.h` | `modulatorAssignBarHeight` 28 → 26, new `modulatorAssignBarGap`, dock comment rewritten |
| `src/Graphics/Configs/ConfigFactory.h` | include, getter, setter and map for `ConfirmPopupConfig` |
| `src/Graphics/Configs/ConfigFactory.cpp` | card heights 209 → 204, bar padding, every new key registered, getter/setter |
| `src/Graphics/Configs/ConfigKeys.h` | `ConfirmPopupType` enum and the new colour, label, button and edge keys |
| `src/Graphics/Configs/ConfigRegistry.cpp` | `addFamily("ConfirmPopup", ...)` |
| `src/Graphics/Configs/Units/ConfirmPopupConfig.h` | **new**, header-only |
| `src/Graphics/Units/ConfirmPopupComponent.h/.cpp` | **new** |
| `src/Graphics/Units/PresetBrowserComponent.h/.cpp` | Delete becomes one entry that raises the popup |
| `src/Tests/UnitTests/EditorLayoutTests.cpp` | dock stack includes the gap and the rack inset |
| `src/Tests/UnitTests/PresetBrowserMenuTests.cpp` | delete-confirmation cases |
| `res/manual/preset-browser.md` | menu entry says Delete asks first |
| `docs/plugin-vision.md` | §presets implementation design, Delete bullet |
| `docs/conventions.md`, `docs/glossary.md`, `docs/structure.md` | one line each |
| `docs/human-documentation/src/...` | mirrors for the new and changed files (write-only) |

---

## 1. Dock gap

The rack currently starts 5px above the bar's bottom edge and paints over it, so there is no gap.

Dock arithmetic after this chapter: 20 header + 3 padding + 26 bar + 2 gap + 5 rack inset + 204 card + 10 bottom gap = 270.

- [x] **Test first** (`EditorLayoutTests.cpp`, case "the dock's contents fit its height"): add `Constants::modulatorAssignBarGap + Constants::modulatorRackInset` to `stack` after `modulatorAssignBarHeight`, and change the `expect(stack <= ...)` to `expectEquals(stack, Constants::modulatorPanelHeight, ...)` keeping its message.
  - It is a registry/config lookup check (testing rule 1); it fails until the constants and configs below change.
- [x] `Constants.h`: `modulatorAssignBarHeight = 26`, and add below it:
  ```cpp
  /** The gap between the assign bar's bottom and the modulator rack's top, in pixels. */
  static constexpr int modulatorAssignBarGap = 2;
  ```
- [x] `Constants.h`: rewrite the dock comment's sum sentence to "20 of header strip, 3 of panel padding, 26 of assign bar, a 2 gap, 5 of rack inset, a 204-tall card and 10 of bottom gap sum to exactly it."
  - The gap is emergent from the bottom-anchored layout in `PluginEditor::layoutModulatorDock()`, which is not changed; the constant exists so the test states it.
- [x] `ConfigFactory.cpp`: `edgeConfigs.emplace(ModulationBar_Padding, EdgeConfig(12, 3));` and the comment above `modulationChipConfigs` (line ~980) reads "20px of chip inside a 26px strip, which is the 3px of vertical padding above and below it."
- [x] `ConfigFactory.cpp`: every 209 below becomes 204.
  - `AhdsrConfig(..., 357, 209, AhdsrCard_Padding)` → `357, 204`.
  - `ModWheelConfig(..., 6.0f, 209, 209)` → `204, 204`; its comment becomes "204 square: the anchor card's height, so the dock's arithmetic is unchanged."
  - `LfoConfig(..., 320, 209, LfoCard_Padding, ...)` → `320, 204`.
  - `panelConfigs` `AhdsrPanel` `357, 209` → `357, 204`; replace its "209 rather than the 214" comment paragraph with "204 since 2026-10-24, when 5px went to the gap under the assign bar."
  - `panelConfigs` `LfoPanel` `320, 209` → `320, 204`, comment "320x204".
  - `panelConfigs` `ModWheelPanel` `209, 209` → `204, 204`.
- [x] Run `python scripts/run_unit_tests.py --filter EditorLayout`.
- [x] Docs: update `docs/human-documentation/src/Core/Util/Constants.md` for the new gap constant.
- [x] Commit `fix(dock): two-pixel gap between the assign bar and the cards`.

---

## 2. Confirm popup

A generic confirmation box, since the plugin has no dialog of any kind yet.

### `src/Graphics/Configs/Units/ConfirmPopupConfig.h` (new, header-only)

Shape copied from `ParameterPopupConfig.h`, constructor defined inline as a member-initializer list; class doc: "Style data for a ConfirmPopupComponent: the dimmed backdrop, the centred box, its message label and its two buttons."

```cpp
#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

class ConfirmPopupConfig
{
public:
    ConfirmPopupConfig(ConfigKeys::StateColorType backdropKey, float backdropOpacity,
                       ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                       ConfigKeys::TextLabelStaticType messageKey, ConfigKeys::ButtonTextType buttonKey,
                       float outlineWidth, int boxWidth, int boxHeight,
                       int buttonWidth, int buttonHeight, int buttonGap,
                       std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);

    [[nodiscard]] ConfigKeys::StateColorType      getBackdropKey()     const { return backdropKey; }
    [[nodiscard]] float                           getBackdropOpacity() const { return backdropOpacity; }
    [[nodiscard]] ConfigKeys::StateColorType      getBackgroundKey()   const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType      getOutlineKey()      const { return outlineKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getMessageKey()      const { return messageKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType      getButtonKey()       const { return buttonKey; }
    [[nodiscard]] float getOutlineWidth() const { return outlineWidth; }
    [[nodiscard]] int   getBoxWidth()     const { return boxWidth; }
    [[nodiscard]] int   getBoxHeight()    const { return boxHeight; }
    [[nodiscard]] int   getButtonWidth()  const { return buttonWidth; }
    [[nodiscard]] int   getButtonHeight() const { return buttonHeight; }
    [[nodiscard]] int   getButtonGap()    const { return buttonGap; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    bool operator==(const ConfirmPopupConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ConfirmPopupConfig>& describeFields();

private:
    ConfigKeys::StateColorType      backdropKey;
    float                           backdropOpacity;
    ConfigKeys::StateColorType      backgroundKey;
    ConfigKeys::StateColorType      outlineKey;
    ConfigKeys::TextLabelStaticType messageKey;
    ConfigKeys::ButtonTextType      buttonKey;
    float outlineWidth;
    int   boxWidth;
    int   boxHeight;
    int   buttonWidth;
    int   buttonHeight;
    int   buttonGap;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
```

- `describeFields()` is defined inline like `ParameterPopupConfig`'s, one `Fields::member` per field in declaration order; `backdropOpacity` takes `FieldBounds { 0.0, 1.0 }`, the five ints and `outlineWidth` take `FieldBounds::nonNegative()`.
- Constructor `@param` docs: `backdropOpacity` is "alpha applied to the backdrop colour, 0..1"; the size fields are "pixels, authored against the 1300x700 reference"; `buttonGap` is "pixels between the two buttons and between the button row and the message".

### `src/Graphics/Units/ConfirmPopupComponent.h` (new)

Create with `python scripts/new_file.py --name ConfirmPopupComponent --type component --dest src/Graphics/Units`.

```cpp
#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Units/ConfirmPopupConfig.h"

/**
    A centred box asking the user to confirm one action, over a backdrop that dims and blocks the
    whole window beneath it.

    Generic: the message and the confirm button's label are constructor content, and what confirming
    MEANS leaves through onConfirm.

    Message thread only. Held by its raiser, which owns its lifetime; it removes itself from its
    parent when answered but never deletes itself.
*/
class ConfirmPopupComponent  : public BaseComponent
{
public:
    /** Resolves `key`'s config and builds the label and the confirm and Cancel buttons; throws if `key` was never registered. */
    ConfirmPopupComponent(ConfigKeys::ConfirmPopupType key, const juce::String& message,
                          const juce::String& confirmLabel);

    /** Fired after the popup has removed itself, when the user confirms; do not destroy the popup inside it. */
    std::function<void()> onConfirm;

    /** Fired after the popup has removed itself, when the user cancels; do not destroy the popup inside it. */
    std::function<void()> onCancel;

    /**
        Covers `anchor`'s NavigationHost, or its top-level component outside one, and takes keyboard focus.

        @returns false and does nothing when that cover would be `anchor` itself, which is the
                 headless and parentless case.
    */
    bool showOver(juce::Component& anchor);

    /** Removes the popup from its parent without firing anything; a no-op when it has none. */
    void dismiss();

    /** Dismisses, then fires onConfirm. */
    void confirm();

    /** Dismisses, then fires onCancel. */
    void cancel();

    /** Whether the popup is currently parented. */
    [[nodiscard]] bool isOpen() const noexcept { return getParentComponent() != nullptr; }

    /** The centred box, in this component's coordinates. */
    [[nodiscard]] juce::Rectangle<int> getBoxBounds() const;

    /** Return confirms, Escape cancels, Tab is consumed; every other key is declined. */
    bool keyPressed(const juce::KeyPress& key) override;

    /** A press outside the box cancels; a press inside it does nothing. */
    void mouseDown(const juce::MouseEvent& e) override;

    /** Keeps covering the parent when it resizes. */
    void parentSizeChanged() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const ConfirmPopupConfig& config;

    std::unique_ptr<TextLabelStaticComponent> messageLabel;
    std::unique_ptr<ButtonTextComponent> confirmButton;
    std::unique_ptr<ButtonTextComponent> cancelButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConfirmPopupComponent)
};
```

### `ConfirmPopupComponent.cpp` behaviour

- Includes: `Core/Managers/ColorManager.h`, `Graphics/Configs/ConfigFactory.h`, `Graphics/Navigation/NavigationHost.h`.
- Constructor: `setNavigationRole(Role::Level)`, `setTitle("Confirm")`; builds `messageLabel` from `config.getMessageKey()`, `confirmButton` with `confirmLabel.toStdString()` and `cancelButton` with `"Cancel"`, both from `config.getButtonKey()`; `confirmButton->onClick = [this] { confirm(); }`, `cancelButton->onClick = [this] { cancel(); }`; all three `addAndMakeVisible`.
- `showOver()`:
  ```cpp
  auto* host = NavigationHost::findFor(anchor);
  auto* top = host != nullptr ? &host->asNavigationHostComponent() : anchor.getTopLevelComponent();

  if (top == nullptr || top == &anchor)
      return false;

  setBounds(top->getLocalBounds());

  if (host != nullptr)
      host->addNavigablePopup(*this);
  else
  {
      top->addAndMakeVisible(this);
      toFront(false);
  }

  grabKeyboardFocus();
  return true;
  ```
- `dismiss()`: `if (auto* parent = getParentComponent()) parent->removeChildComponent(this);`
- `confirm()`: `auto callback = onConfirm; dismiss(); if (callback) callback();` — `cancel()` the same with `onCancel`.
  - Body comment: the callback is copied first because the raiser may reassign it while handling it.
- `getBoxBounds()`: `getLocalBounds().withSizeKeepingCentre(config.getBoxWidth(), config.getBoxHeight())`.
- `paint()`: `fillAll` with the backdrop key's base colour `.withAlpha(config.getBackdropOpacity())`; `fillRect(getBoxBounds())` with the background key's base; `drawRect(getBoxBounds(), (int) config.getOutlineWidth())` with the outline key's base — colours resolved as in `ParameterPopupComponent::paint()`.
- `resized()`:
  ```cpp
  auto content = getBoxBounds();

  if (const auto key = config.getPaddingKey())
  {
      const auto& padding = ConfigFactory::getInstance().getEdgeConfig(*key);
      content = content.withTrimmedTop(padding.getTop()).withTrimmedRight(padding.getRight())
                       .withTrimmedBottom(padding.getBottom()).withTrimmedLeft(padding.getLeft());
  }

  auto buttons = content.removeFromBottom(config.getButtonHeight());
  content.removeFromBottom(config.getButtonGap());
  messageLabel->setBounds(content);

  cancelButton->setBounds(buttons.removeFromRight(config.getButtonWidth()));
  buttons.removeFromRight(config.getButtonGap());
  confirmButton->setBounds(buttons.removeFromRight(config.getButtonWidth()));
  ```
  - Body comment: placed with `setBounds` rather than `layoutRow()`, like `ParameterPopupComponent`, because a floating popup is not scaled.
- `keyPressed()`: `returnKey` → `confirm()`, `escapeKey` → `cancel()`, `tabKey` → consumed; each returns true, everything else false.
- `mouseDown()`: `if (! getBoxBounds().contains(e.getPosition())) cancel();`
- `parentSizeChanged()`: `if (auto* parent = getParentComponent()) setBounds(parent->getLocalBounds());`

### Keys and registration

- [x] `ConfigKeys.h`, each with a one-line trailing comment like its neighbours:
  - `enum ConfirmPopupType { ConfirmPopup };` placed alphabetically among the family enums (before `ConsoleType`).
  - `StateColorType`: `ConfirmPopup_Backdrop`, `ConfirmPopup_Background`, `ConfirmPopup_Outline`, `ConfirmPopupTextLabelStatic_Message_Text`, `ConfirmPopupButton_Background`, `ConfirmPopupButton_Outline`, `ConfirmPopupButton_Text`.
  - `TextLabelStaticType`: `ConfirmPopupTextLabelStatic_Message`.
  - `ButtonTextType`: `ConfirmPopupButton`.
  - `EdgeType`: `ConfirmPopup_Padding`.
- [x] `ConfigFactory.cpp` registrations, each next to its `ParameterPopup` counterpart:
  - `ConfirmPopup_Backdrop` → `StateColorConfig(ColorManager::Black)`.
  - `ConfirmPopup_Background` → `StateColorConfig(ColorManager::Background_popup)`; `ConfirmPopup_Outline` → `StateColorConfig(ColorManager::Foreground_2)`.
  - `ConfirmPopupTextLabelStatic_Message_Text` → `StateColorConfig(ColorManager::Text_header)`.
  - `ConfirmPopupButton_Background/_Outline/_Text` → the same three `StateColorConfig`s as `ManualViewerButton_Background/_Outline/_Text`.
  - `textLabelStaticConfigs.emplace(ConfirmPopupTextLabelStatic_Message, TextLabelStaticConfig(ConfirmPopupTextLabelStatic_Message_Text, FontManager::Main, 14, false, juce::Justification::centred));`
  - `buttonTextConfigs.emplace(ConfirmPopupButton, ButtonTextConfig(ConfirmPopupButton_Background, ConfirmPopupButton_Outline, ConfirmPopupButton_Text, FontManager::Main, 13, 1.0f, 3.0f));`
  - `edgeConfigs.emplace(ConfirmPopup_Padding, EdgeConfig(10));`
  - `confirmPopupConfigs.emplace(ConfirmPopup, ConfirmPopupConfig(ConfirmPopup_Backdrop, 0.5f, ConfirmPopup_Background, ConfirmPopup_Outline, ConfirmPopupTextLabelStatic_Message, ConfirmPopupButton, 1.0f, 280, 100, 80, 24, 8, ConfirmPopup_Padding));`
- [x] `ConfigFactory.h`: `#include "Graphics/Configs/Units/ConfirmPopupConfig.h"`; getter `[[nodiscard]] const ConfirmPopupConfig& getConfirmPopupConfig(ConfigKeys::ConfirmPopupType key);` with doc "The ConfirmPopupConfig registered for `key`. Throws if that key was never populated."; setter `void setConfirmPopupConfig(ConfigKeys::ConfirmPopupType key, const ConfirmPopupConfig& config);` with doc "Registers or replaces `key`'s ConfirmPopupConfig. Existing references to it see the new value."; member `std::map<ConfigKeys::ConfirmPopupType, ConfirmPopupConfig> confirmPopupConfigs;` — all three alphabetically placed like their neighbours.
- [x] `ConfigFactory.cpp`: getter `return confirmPopupConfigs.at(key);` and setter `confirmPopupConfigs.insert_or_assign(key, config);`.
- [x] `ConfigRegistry.cpp`: `addFamily("ConfirmPopup", &ConfigFactory::getConfirmPopupConfig, &ConfigFactory::setConfirmPopupConfig);` in alphabetical position.
- [x] Create the config header and the component pair as specified above.
- [x] Not testable on its own in this chapter; its transitions are tested through the browser in chapter 3.
- [x] Docs: `docs/structure.md` gains `ConfirmPopupConfig` under `Configs/Units` and `ConfirmPopupComponent` under `Units`; `docs/glossary.md` gains "**Confirm popup** — the centred box over a dimmed window that asks before a destructive action."; new mirrored docs `docs/human-documentation/src/Graphics/Units/ConfirmPopupComponent.md` and `docs/human-documentation/src/Graphics/Configs/Units/ConfirmPopupConfig.md`.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Run `python scripts/run_unit_tests.py`, which builds the new family into the tests.
- [x] Commit `feat(ui): generic confirm popup over a dimmed window`.

---

## 3. Delete through the popup

The browser's Delete entry raises the popup instead of opening a one-entry submenu.

- [x] **Tests first** in `PresetBrowserMenuTests.cpp` (state-machine transitions, testing rule 1; no new file, so the cap of 58 is untouched):
  - Rename the case "file actions appear only when wired, Delete as one folder row" to "file actions appear only when wired, Delete as one row"; its count of 3 stands.
  - New case "Delete opens a confirmation instead of deleting": wire only `onDelete` (counter), `openMenu()`, `chooseRow(parent, 1)`; expect the menu closed, `browser.getDeleteConfirm() != nullptr`, counter 0.
  - New case "the confirmation deletes once on confirm and never on cancel": open it as above, then
    - `popup->keyPressed(juce::KeyPress(juce::KeyPress::returnKey))` → counter 1, `getDeleteConfirm() == nullptr`;
    - reopen, `keyPressed(escapeKey)` → counter still 1, closed;
    - reopen, synthetic `mouseDown` at `(1, 1)` on the popup (the backdrop, built like `chooseRow`'s event) → counter still 1, closed;
    - reopen, find the `ButtonTextComponent` child whose `getLabel() == "Delete"` and call its `onClick()` → counter 2, closed.
  - Add `#include "Graphics/Units/ConfirmPopupComponent.h"` and `#include "Graphics/Components/Interactive/ButtonTextComponent.h"`.
  - Update the class doc's "Deliberately not covered" sentence to say the confirmation's routing is covered and what Delete does to files is not.
- [x] `PresetBrowserComponent.cpp`:
  - `deleteConfirmId = "delete-confirm"` becomes `deleteId = "delete"`.
  - `rebuildMenu()`: `nodes.push_back({ "Delete", deleteId, {} });`
  - The handler: `else if (id == deleteId && onDelete) beginDeleteConfirm();`
  - `setCurrentPreset()` also stores `currentDisplayName = displayName;`.
  - New:
    ```cpp
    void PresetBrowserComponent::beginDeleteConfirm()
    {
        deleteConfirm = std::make_unique<ConfirmPopupComponent>(
            ConfigKeys::ConfirmPopup, "Delete \"" + currentDisplayName + "\"?", "Delete");

        deleteConfirm->onConfirm = [this]
        {
            endDeleteConfirm();

            if (onDelete)
                onDelete();
        };
        deleteConfirm->onCancel = [this] { endDeleteConfirm(); };

        if (! deleteConfirm->showOver(*this))
            deleteConfirm.reset();
    }

    void PresetBrowserComponent::endDeleteConfirm()
    {
        if (auto* host = NavigationHost::findFor(*this); host != nullptr && host->isKeyboardNavigationEnabled())
            menuButton->grabKeyboardFocus();
    }

    ConfirmPopupComponent* PresetBrowserComponent::getDeleteConfirm() const noexcept
    {
        return deleteConfirm != nullptr && deleteConfirm->isOpen() ? deleteConfirm.get() : nullptr;
    }
    ```
  - Include `Graphics/Navigation/NavigationHost.h`.
- [x] `PresetBrowserComponent.h`:
  - `#include "Graphics/Units/ConfirmPopupComponent.h"`.
  - `onDelete` doc becomes "Fired when Delete is confirmed in its popup."
  - Public: `/** The open delete confirmation, or nullptr when none is showing. */ [[nodiscard]] ConfirmPopupComponent* getDeleteConfirm() const noexcept;`
  - Private: `/** Raises the delete confirmation over this browser's window; does nothing when there is no window to cover. */ void beginDeleteConfirm();` and `/** Returns keyboard focus to the menu button when keyboard navigation is on; the popup has already removed itself. */ void endDeleteConfirm();`
  - Private members after `menu`: `std::unique_ptr<ConfirmPopupComponent> deleteConfirm;` with the comment "Kept until the next raise or this browser's destruction, because its own button's click is on the stack when it is answered." and `juce::String currentDisplayName { "Init" };`.
- [x] Run `python scripts/run_unit_tests.py --filter PresetBrowserMenu`.
- [x] Docs:
  - `docs/plugin-vision.md`, presets "Implementation design" bullet becomes "Each browser's menu offers Save, Save As, Rename, Delete and Show in Folder; Delete asks in a centred popup over the dimmed window, replacing a one-entry confirm submenu the developer found a strange usage pattern (2026-10-24)."
  - `docs/conventions.md`, UI section: "A destructive action confirms through `ConfirmPopupComponent`, never through a confirm submenu (2026-10-24)."
  - `res/manual/preset-browser.md` Menu Beginner text: "Delete manage preset files" becomes "Delete manage preset files (Delete asks first)".
  - `docs/structure.md` `PresetBrowserComponent` line gains "; Delete confirms in a `ConfirmPopupComponent`".
  - `docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md` updated for the popup.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Commit `feat(presets): Delete confirms in a popup`.
- [x] Run `python scripts/run_screenshot_tests.py` once; all four keys are expected to pass unchanged, since none contains the dock or the popup.
