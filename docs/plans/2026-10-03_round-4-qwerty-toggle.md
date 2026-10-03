# Round 4 — The keyboard toggle moves into the voice section and works everywhere

Computer-keyboard notes leave the main menu for an icon toggle in the voice section, and play whenever
the editor has keyboard focus instead of only while the keys do.

## Status

- Last completed: chapter 3 (the plan is finished).
- Next: round-5, `2026-10-03_round-5-poly-legato.md`.
- Drift: none known.

## Decisions

- The voice section becomes three rows: Voices, value, Legato; Glide, value, Scaled; Keyboard, toggle, Always/Overlap (Always below Scaled, as the developer laid it out).
- The toggle is a latching icon button (Phosphor `keyboard`, U+E2D8) as wide as a draggable value, with a "Keyboard" caption to its left.
- The section narrows from 220px to 166px: the Always/Overlap column goes, and the caption column widens from 42 to 58 to fit "Keyboard".
- Rows are 22px with a 3px gap, so three fit the strip's 72px content height.
- The "Computer Keyboard Notes" main-menu entry is removed; the setting itself stays per host in `UserSettingsManager`.
- Notes come from a `juce::KeyListener` on the editor, so any focused child that does not consume a key passes it on, and a text field still takes its typing.
- Keys with Ctrl, Alt or Command held are never notes, so editor shortcuts keep working.
- A held note whose key is no longer down is released by a 30ms poll, so losing window focus mid-note cannot leave it stuck.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Configs/Components/ButtonIconConfig.h` | `latching` |
| `src/Graphics/Components/Interactive/ButtonIconComponent.h` / `.cpp` | Toggle state |
| `src/Keyboard/QwertyNoteInput.h` / `.cpp` | New: the editor-wide listener |
| `src/Keyboard/PianoKeysComponent.h` / `.cpp` | QWERTY code removed |
| `src/Keyboard/VoiceSectionConfig.h`, `VoiceSectionComponent.h` / `.cpp` | Third row, toggle |
| `src/Keyboard/KeyboardStripComponent.h` / `.cpp` | Forwards the toggle |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | `VoiceKeyboardButtonIcon`, widths |
| `src/Graphics/Units/PresetBrowserComponent.h` / `.cpp` | Menu entry removed |
| `src/PluginEditor.h` / `.cpp` | Owns and wires the listener |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | Round-trip rebuilds follow the config changes |
| `docs/plugin-vision.md`, `docs/glossary.md`, `docs/structure.md`, `docs/human-documentation/` | QWERTY mode |

## 1. A latching icon button

- [x] Append `bool latching = false` as `ButtonIconConfig`'s last constructor parameter, mirroring `ButtonTextConfig` (doc, field, `isLatching()` getter, `describeFields()` row).
- [x] Add to `ButtonIconComponent`, public:

```cpp
    /** Fired with the new state whenever the latched state changes through a click or a notifying setToggleState(). */
    std::function<void(bool)> onToggle;

    /**
        Sets the latched state; works on a non-latching button too, since this is an owner's call.

        @param notification dontSendNotification sets it silently; anything else invokes onToggle.
    */
    void setToggleState(bool shouldBeOn, juce::NotificationType notification);

    /** Whether the button is latched on. */
    [[nodiscard]] bool getToggleState() const noexcept { return toggledOn; }
```

- [x] Add, private: `void clicked() override;` (flips the state with `sendNotification` only when `config.isLatching()`), `[[nodiscard]] std::optional<StateColorConfig::State> currentState() const override;` (Select while pressed or toggled on, else the base's answer), and `bool toggledOn = false;`.
- [x] `setToggleState()` repaints, and calls `onToggle` only when the state changed and `notification != juce::dontSendNotification`.
- [x] Not testable (rule 2); commit `feat(widgets): an icon button can latch`; tick; update Status.

## 2. Notes from anywhere in the editor

- [x] Create `QwertyNoteInput` with `python scripts/new_file.py --name QwertyNoteInput --type cpp --dest src/Keyboard` and declare it:

```cpp
#pragma once

#include <JuceHeader.h>

#include <map>

#include "Keyboard/KeyboardInput.h"

/**
    Plays notes from the computer keyboard while enabled, for any key that reaches the component it listens on.

    Ableton's layout from KeyboardInput: A is the base C, Z and X shift the octave, every note at a fixed
    velocity. A key with Ctrl, Alt or Command held is never a note.

    Threading: message thread only.
*/
class QwertyNoteInput  : public juce::KeyListener,
                         private juce::Timer
{
public:
    /** `input` must outlive this. */
    explicit QwertyNoteInput(KeyboardInput& input);

    /** Releases every note it still holds. */
    ~QwertyNoteInput() override;

    /** Turns playing on or off; off releases every held note. */
    void setEnabled(bool shouldBeEnabled);

    [[nodiscard]] bool isEnabled() const noexcept { return enabled; }

    /** Starts a note or shifts the octave; consumes only the keys it uses. */
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;

    /** Releases every held note whose key is no longer down; never consumes the event. */
    bool keyStateChanged(bool isKeyDown, juce::Component* originatingComponent) override;

    /** How often held keys are re-checked, so a key released while the window lacked focus still ends its note. */
    static constexpr int releasePollMs = 30;

private:
    /** Releases every held note whose key is no longer down, and stops the poll once none are held. */
    void timerCallback() override;

    /** Releases every held note whose key is no longer down. */
    void releaseLiftedKeys();

    /** Releases every held note. */
    void releaseAll();

    KeyboardInput& input;
    bool enabled = false;
    int base = KeyboardInput::qwertyDefaultBase;

    // Key code -> the note it started, so a release ends the note it began even after an octave shift.
    std::map<int, int> heldNotes;
};
```

- [x] Implement `keyPressed()` from `PianoKeysComponent::keyPressed()`'s body, returning false first when `! enabled` or when `key.getModifiers()` has Ctrl, Alt or Command down, and `startTimer(releasePollMs)` after a note starts.
- [x] Implement `keyStateChanged()` and `timerCallback()` through `releaseLiftedKeys()` (the loop from `PianoKeysComponent::keyStateChanged()`), with `timerCallback()` calling `stopTimer()` once `heldNotes` is empty.
- [x] Delete from `PianoKeysComponent` `setQwertyEnabled()`, `keyPressed()`, `keyStateChanged()`, `focusLost()`, `releaseQwertyNotes()`, `qwertyEnabled`, `qwertyBase`, `qwertyNotes` and `#include <map>`, and drop the computer keyboard from its class comment.
- [x] In `PluginEditor.h` add `#include "Keyboard/QwertyNoteInput.h"` and a member `std::unique_ptr<QwertyNoteInput> qwertyInput;` declared before `keyboardStrip`.
- [x] In the editor constructor build it from `p.getKeyboardInput()`, `setEnabled()` it from `UserSettingsManager::getInstance().isQwertyNotesEnabled(isStandalone(p))`, and `addKeyListener(qwertyInput.get())`; call `removeKeyListener(qwertyInput.get())` first in the destructor.
- [x] Add `QwertyNoteInput.h/.cpp` under `Keyboard/` in `docs/structure.md`.
- [x] Not testable (rule 1: focus routing has no implementation-independent answer); commit `feat(keyboard): computer-keyboard notes play wherever the editor has focus`; tick; update Status.

## 3. The toggle in the voice section

- [x] In `VoiceSectionConfig`, delete `modeKey`'s neighbour `modeWidth` (parameter, field, getter, `describeFields()` row) and add `ConfigKeys::ButtonIconType keyboardKey` after `modeKey` (doc: `@param keyboardKey Key for the computer-keyboard toggle.`) with its field, getter `getKeyboardKey()` and `describeFields()` row.
- [x] Add `VoiceKeyboardButtonIcon, // The voice section's computer-keyboard toggle` to `ConfigKeys::ButtonIconType`, and its factory entry `ButtonIconConfig(VoiceToggleButton_Background, VoiceToggleButton_Outline, VoiceToggleButton_Text, FontManager::Icon, 14, 1.0f, 3.0f, std::nullopt, std::nullopt, VoiceToggleButton_Margin, true)`.
- [x] In `ConfigFactoryTests.cpp`, make the `VoiceSectionConfig` round-trip rebuild pass `original.getKeyboardKey()` and drop `getModeWidth()`, and the `ButtonIconConfig` rebuild pass `original.isLatching()` last.
- [x] Change the `VoiceSection` factory entry to `VoiceSectionConfig(VoiceTextLabelStatic, VoiceTextLabelDraggable, VoiceToggleButton, GlideOverlapButton, VoiceKeyboardButtonIcon, 58, 48, 60, 22, 3)` and the `KeyboardStrip` entry's voice section width from `220` to `166`.
- [x] Add to `VoiceSectionComponent`, public:

```cpp
    /** Fired with the new state when the user flips the computer-keyboard toggle. */
    std::function<void(bool)> onKeyboardToggled;

    /** Shows whether computer-keyboard notes are on, without firing onKeyboardToggled. */
    void setKeyboardEnabled(bool enabled);
```

- [x] Add, private: `std::unique_ptr<TextLabelStaticComponent> keyboardCaption;` (text "Keyboard") and `std::unique_ptr<ButtonIconComponent> keyboardButton;` (glyph `0xE2D8` named `iconKeyboard` in the file's anonymous namespace), wiring `keyboardButton->onToggle` to `onKeyboardToggled`.
- [x] Rewrite `resized()` as three rows of caption, value-width cell, toggle-width cell: Voices/Legato, Glide/Scaled, Keyboard/Always-Overlap, each row `getRowHeight()` tall with `getRowGap()` between; update the class comment to the three rows.
- [x] In `KeyboardStripComponent`, make `setQwertyEnabled()` forward to `voices->setKeyboardEnabled()`, and add `/** Fired with the new state when the voice section's keyboard toggle is flipped. */ std::function<void(bool)> onQwertyToggled;`, forwarded from `voices->onKeyboardToggled`.
- [x] In the editor, keep `keyboardStrip->setQwertyEnabled(...)` for the initial state and set `keyboardStrip->onQwertyToggled` to store and save the setting through `UserSettingsManager` (as the old `onToggleQwertyNotes` lambda did) and call `qwertyInput->setEnabled(on)`.
- [x] Delete the old `presetBrowser->isQwertyNotesEnabled` and `onToggleQwertyNotes` lambdas from the editor, and from `PresetBrowserComponent` the two members, `qwertyNotesId`, the menu entry, its dispatch branch and the `setSelectedId` line.
- [x] Update `docs/plugin-vision.md` §4.7's computer-keyboard bullet and its voice-section bullet, and `docs/glossary.md`'s **QWERTY mode** entry: toggled from the voice section, active whenever the editor has focus and no text field takes the key.
- [x] Not testable (rule 2); commit `feat(keyboard): the computer-keyboard toggle lives in the voice section`; tick; update Status.
- [x] Update every `docs/human-documentation/` file mirroring a source file this plan changed, and write one for `QwertyNoteInput`.
