# Keyboard navigation 6 — Screen-reader metadata and the help entry

Gives every navigable component the accessibility handler §10's per-component contract asks for, and adds the menu entry that shows the key scheme.

## Status

- FINISHED 2026-10-04; all four chapters committed; the set is complete and there is no active plan.
- Order: nav-1-substrate → nav-2-parameters → nav-3-menus → nav-4-surfaces → nav-5-graphs → **nav-6-accessibility-and-help**.
- Next: none.
- Drift: a text button also takes its label as its title, so its screen-reader name is what it says; `setNavigationRole()` invalidates the accessibility handler; the help table carries a `textHeight` constant.

## Decisions

- (D) Screen-reader handlers ship in this set, one per kind of stop, rather than a set of their own.
- (D) A "Keyboard Navigation" entry in the preset browser's menu opens a floating window listing the keys.
- A level reports the group role, a Transparent component the ignored role (so its children are promoted), and a leaf the role of its kind: slider, button or toggle button, combo box.
- A parameter leaf's name and value text come from its `EditableParameter`, so the screen reader reads what the popup shows.
- Graph handles and curve points are not exposed; their values stay reachable through the envelope card's knobs and fields.
- The controller announces a value change after every successful key adjust, so a screen reader speaks each step.
- Components without visible text get a JUCE title at construction, in Title Case.
- The help window is a singleton: a second open brings the existing one to the front.
- The entry appears only on a browser whose owner wired it, which is the editor's own bar, matching "Console".

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Navigation/NavigationAccessibility.h` / `.cpp` | New: the parameter, button and dropdown handlers |
| `src/Graphics/Navigation/Navigable.h` / `.cpp` | `notifyAccessibilityValueChanged()` |
| `src/Graphics/Navigation/NavigationController.cpp` | Announces after an adjust |
| `src/Graphics/Navigation/NavigationHelpComponent.h` / `.cpp` | New: the key table |
| `src/Graphics/Components/BaseComponent.h` / `.cpp` | Role-based handler |
| `src/Graphics/Components/InteractiveSlider/KnobComponent.h` / `.cpp` | Parameter handler |
| `src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h` / `.cpp` | Parameter handler when bound |
| `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h` / `.cpp` | Parameter handler |
| `src/Keyboard/WheelComponent.h` / `.cpp` | Parameter handler |
| `src/Graphics/Components/Interactive/ButtonTextComponent.h` / `.cpp` | Button handler |
| `src/Graphics/Components/Interactive/ButtonIconComponent.h` / `.cpp` | Button handler |
| `src/Modulation/ModulationChipComponent.h` / `.cpp` | Button handler |
| `src/Graphics/Components/Interactive/MenuDropdownComponent.h` / `.cpp` | Dropdown handler |
| `src/Graphics/Units/PresetBrowserComponent.h` / `.cpp` | Titles; `onOpenKeyboardHelp` and its entry |
| Every icon button and dropdown construction site listed in chapter 2 | `setTitle()` |
| Every level listed in chapter 2 | `setTitle()` |
| `src/PluginEditor.h` / `.cpp` | Region titles; opens the help window |
| `docs/structure.md` | The two new files |
| `docs/human-documentation/src/` | New docs for the two new files; the docs of every other source file above |

## 1. The handlers

Not testable: what a screen reader announces is verified by listening (testing rule 2).

- [x] `python scripts/new_file.py --name NavigationAccessibility --type cpp --dest src/Graphics/Navigation`, header:

```cpp
#pragma once

#include <JuceHeader.h>
#include <functional>

#include "Core/Parameters/EditableParameter.h"

class BaseInteractiveComponent;
class MenuDropdownComponent;

/** A parameter's value as a screen reader sees it: normalised 0..1, with the parameter's own text. */
class ParameterAccessibilityValue  : public juce::AccessibilityValueInterface
{
public:
    /** `parameter` must outlive this. */
    explicit ParameterAccessibilityValue(EditableParameter& parameter);

    [[nodiscard]] bool isReadOnly() const override { return false; }
    [[nodiscard]] double getCurrentValue() const override;
    [[nodiscard]] juce::String getCurrentValueAsString() const override;

    /** Writes `newValue`, clamped to 0..1, as one complete gesture. */
    void setValue(double newValue) override;

    /** Reads `newValue` as a plain number in the parameter's own units, clamps it to the range, and writes it. */
    void setValueAsString(const juce::String& newValue) override;

    [[nodiscard]] AccessibleValueRange getRange() const override;

private:
    EditableParameter& parameter;
};

/** A slider-role handler for a control that edits an EditableParameter; its title falls back to the parameter's name. */
class ParameterAccessibilityHandler  : public juce::AccessibilityHandler
{
public:
    /** Both must outlive this. */
    ParameterAccessibilityHandler(juce::Component& component, EditableParameter& parameter);

    [[nodiscard]] juce::String getTitle() const override;

private:
    EditableParameter& parameter;
};

/** A button-role handler pressing through performClick(); a toggle button when `isOn` is set, reporting its state. */
class ButtonAccessibilityHandler  : public juce::AccessibilityHandler
{
public:
    /** `button` must outlive this; `isOn` empty means a plain button. */
    ButtonAccessibilityHandler(BaseInteractiveComponent& button, std::function<bool()> isOn);

    [[nodiscard]] juce::AccessibleState getCurrentState() const override;

private:
    std::function<bool()> isOn;
};

/** A combo-box-role handler: its value is the selected entry's text, and press opens the list under keyboard navigation. */
class DropdownAccessibilityHandler  : public juce::AccessibilityHandler
{
public:
    /** `dropdown` must outlive this. */
    explicit DropdownAccessibilityHandler(MenuDropdownComponent& dropdown);
};
```

- [x] `ParameterAccessibilityValue`: `getCurrentValue` returns `parameter.getValue()`; `getCurrentValueAsString` returns `parameter.getTextForValue(parameter.getValue(), 64)` followed by a space and `getLabel()` when the label is not empty; `setValue` uses `NavigationStep::write(parameter, (float) jlimit(0.0, 1.0, newValue))`; `setValueAsString` clamps `newValue.getDoubleValue()` to the plain range and writes `convertTo0to1` of it; `getRange` is `{ { 0.0, 1.0 }, 0.0 }`.
- [x] `ParameterAccessibilityHandler` passes `juce::AccessibilityRole::slider`, no actions, and `Interfaces { std::make_unique<ParameterAccessibilityValue>(parameter) }`; `getTitle` returns the component's title when not empty, else `parameter.getName(64)`.
- [x] `ButtonAccessibilityHandler` passes `toggleButton` when `isOn` is set else `button`, and `AccessibilityActions().addAction(press, ...)`, plus `toggle` with the same callback when `isOn` is set, each calling `button.performClick()`; `getCurrentState` adds `withCheckable()` when `isOn` is set and `withChecked()` when it returns true.
- [x] `DropdownAccessibilityHandler` passes `comboBox`, actions `press` and `showMenu` both calling `dropdown.activate()`, and a read-only `juce::AccessibilityTextValueInterface` implemented in the `.cpp` as a private nested class returning `dropdown.getSelectedText()`.
- [x] Add to `Navigable`: public non-virtual `void notifyAccessibilityValueChanged();`, documented `Tells a listening screen reader this stop's value just changed.`, calling `notifyAccessibilityEvent(juce::AccessibilityEvent::valueChanged)` on `asNavigableComponent().getAccessibilityHandler()` when non-null.
- [x] In `NavigationController::keyPressed`, call `notifyAccessibilityValueChanged()` on the selected navigable after any `adjust`, `adjustModulation` or `adjustNavigationSubItem` that returned true.
- [x] Commit `feat(accessibility): handlers for parameters, buttons and dropdowns`; tick; update Status.

## 2. Every component reports its role and name

Not testable, for chapter 1's reason.

- [x] `BaseComponent` overrides `std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;`, documented `A level is a group, a Transparent component is ignored so its children are promoted, and a leaf keeps JUCE's default until it overrides this.`; `Level` returns a handler with `AccessibilityRole::group`, `Transparent` returns `createIgnoredAccessibilityHandler(*this)`, `Leaf` returns `juce::Component::createAccessibilityHandler()`.
- [x] `KnobComponent`, `TextLabelDraggableComponent` and `WheelComponent` override `createAccessibilityHandler()` returning `std::make_unique<ParameterAccessibilityHandler>(*this, <their EditableParameter>)`.
- [x] `BoxSliderVerticalComponent` does the same when `editableParameter` is non-null and otherwise returns `juce::Slider::createAccessibilityHandler()`; `setEditableParameter` calls `invalidateAccessibilityHandler()`.
- [x] `ButtonTextComponent` and `ButtonIconComponent` override it with `ButtonAccessibilityHandler`, passing `[this] { return getToggleState(); }` when `config.isLatching()` and an empty function otherwise; `ModulationChipComponent` passes `[this] { return state.getArmed() == source; }`.
- [x] `MenuDropdownComponent` overrides it with `DropdownAccessibilityHandler(*this)`.
- [x] `setTitle` at construction: preset browser `"Previous Preset"`, `"Next Preset"`, `"Menu"`, `"Preset"`; waveform view buttons `"Computed"`, `"Measured"`, `"Spectrum"`, menus `"Scale"`, `"Time"`; modulation row remove button `"Remove Assignment"`; musical scale menus `"Key"`, `"Scale"`; keyboard scale menus `"Highlight Key"`, `"Highlight Scale"`; voice section keyboard button `"Computer Keyboard"`; envelope fit button `"Fit Envelope"`; LFO menus `"Trigger"`, `"Timebase"` and pop-out button `"Pop Out"`; console menu button `"Menu"` and send button `"Send"`.
- [x] `setTitle` on levels: `OvertoneComponent` `"Overtone"`, `TuningPanelComponent` `"Tuning"`, `HarmonicEditor` `"Harmonics"`, `WaveformDisplayComponent` `"Waveform"`, `OutputSectionComponent` `"Output"`, `EffectsStripComponent` `"Effects"`, `HarmonicGlobalsComponent` `"Basics"`, `InsertSlotComponent` `"Insert " + juce::String(blockIndex + 1)`, `AhdsrComponent` `"Amp Envelope"`, `LfoComponent` `"LFO"`, `ModWheelComponent` `"Mod Wheel"`, `KeyboardStripComponent` `"Keyboard"`, `ParameterPopupComponent` `"Parameter"`, `FloatingWindowComponent` its `title` argument; in the editor `headerRegion` `"Header"`, `tabContentRegion` `"Tab Content"`, `modulatorPanel` `"Modulation"`.
- [x] Commit `feat(accessibility): every navigable component reports its role and name`; tick; update Status.

## 3. The help entry

Not testable beyond the existing menu suite, which already proves an unwired entry stays hidden.

- [x] `python scripts/new_file.py --name NavigationHelpComponent --type cpp --dest src/Graphics/Navigation`, header:

```cpp
#pragma once

#include <JuceHeader.h>
#include <array>

#include "Graphics/Components/BaseComponent.h"

/** The key scheme as a two-column table, sized to its rows, for the help window. */
class NavigationHelpComponent  : public BaseComponent
{
public:
    NavigationHelpComponent();

    void paint(juce::Graphics& g) override;

    /** One table row: the keys, and what they do. */
    struct Row
    {
        const char* keys;
        const char* action;
    };

    /** Every row, top to bottom. */
    static constexpr std::array<Row, 10> rows { {
        { "Arrows",         "Move within a level, or adjust a value" },
        { "Page Down",      "Step into a level, or start adjusting" },
        { "Page Up",        "Step out of a level, or stop adjusting" },
        { "Tab / Shift+Tab","Next or previous in the level" },
        { "Enter / Space",  "Press, open, or type a value" },
        { "Alt+Enter",      "What a right click does" },
        { "Ctrl",           "Finer steps while adjusting" },
        { "Shift+Arrows",   "Modulation depth while adjusting" },
        { "Escape",         "Stop adjusting, or close" },
        { "F6",             "Into a floating window and back" }
    } };

private:
    static constexpr int rowHeight = 20;
    static constexpr int keysColumnWidth = 120;
    static constexpr int actionColumnWidth = 260;
    static constexpr int padding = 8;
};
```

- [x] Constructor: `setSize(2 * padding + keysColumnWidth + actionColumnWidth, 2 * padding + (int) rows.size() * rowHeight)`; `paint` fills `ColorManager::Background_popup`, draws each row's keys in `Text_main` and action in `Text_alt` with `FontManager::Main`, left-justified, one `rowHeight` per row inside `padding`.
- [x] `PresetBrowserComponent` gains `std::function<void()> onOpenKeyboardHelp;`, documented `Fired when the "Keyboard Navigation" entry is chosen; the entry is offered only when this is set.`, an id `const juce::String openKeyboardHelpId = "open-keyboard-help";` beside `openConsoleId`, the node `{ "Keyboard Navigation", openKeyboardHelpId, {} }` pushed after Console when wired, and its dispatch branch.
- [x] The editor gains the private member `FloatingLayerComponent::WindowId keyboardHelpWindow = FloatingLayerComponent::invalidWindowId;` commented `// The open help window, so a second open brings it forward instead of stacking another.`, and wires `presetBrowser->onOpenKeyboardHelp` to `bringToFront(keyboardHelpWindow)` when it is open, else `floatingLayer->open(std::make_unique<NavigationHelpComponent>(), "Keyboard Navigation", nullptr, [this] { keyboardHelpWindow = FloatingLayerComponent::invalidWindowId; })`, storing the returned id.
- [x] Run `python scripts/run_unit_tests.py --filter PresetBrowserMenu`.
- [x] Commit `feat(navigation): a help window listing the keys`; tick; update Status.

## 4. Close the set

- [x] Add `NavigationAccessibility` and `NavigationHelpComponent` to `docs/structure.md`.
- [x] Write their docs under `docs/human-documentation/src/Graphics/Navigation/` and update the docs of every other source file this plan touched.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; fix every finding.
- [x] Run the full unit suite with `python scripts/run_unit_tests.py`, then `python scripts/run_screenshot_tests.py` once for the whole set.
- [x] Commit `docs: accessibility and the keyboard help entry`; tick; set Status to finished, with no active plan.
