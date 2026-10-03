# Keyboard strip 2 of 6 — computer keyboard input

The keys play from the computer keyboard while they have focus, on by default in standalone and off in the plugin, with a main-menu toggle.

## Status

- **Finished.** Plan 3 is now active; plans 4–6 open with a ⛔ banner.
- **Last completed:** chapter 2.
- **Next:** nothing; plan 3.
- **Drift:** none; written against `master` at `6cfdf9a`, assuming plan 1 as written.
- **Decisions already taken, so nothing below is open:** Ableton's layout — `a s d f g h j k l ;` are white keys from the base C and `w e t y u o p` the black keys between them; the base starts at C3 (MIDI 60) and `z` / `x` shift it an octave down / up, clamped to 0..120; velocity is a fixed 100; the keys take keyboard focus when clicked; a key not in the layout falls through so §10 navigation keeps working; losing focus releases every computer-keyboard note; the setting is stored per wrapper type in `UserSettingsManager` (standalone default on, plugin default off); the toggle is a "Computer Keyboard Notes" entry in the global preset browser's menu, highlighted while on.
- **Tests:** `KeyboardInputTests` and `UserSettingsManagerTests` gain cases; no new class.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Keyboard/KeyboardInput.h` / `.cpp` | 1 | Two mapping statics. |
| `src/Keyboard/PianoKeysComponent.h` / `.cpp` | 1 | Key handling. |
| `src/Keyboard/KeyboardStripComponent.h` / `.cpp` | 1 | Forwards the enable flag. |
| `src/Core/Managers/UserSettingsManager.h` / `.cpp` | 2 | The two flags. |
| `src/Graphics/Units/PresetBrowserComponent.h` / `.cpp` | 2 | The menu entry. |
| `src/PluginEditor.cpp` | 2 | Reads the setting and wires the entry. |
| `src/Tests/UnitTests/KeyboardInputTests.cpp`, `UserSettingsManagerTests.cpp` | 1, 2 | New cases. |
| `docs/human-documentation/src/Keyboard/PianoKeysComponent.md` | 1 | One section. |

## 1. Playing from the computer keyboard

### `KeyboardInput.h`

Public, after `isNoteOn()`:

```cpp
    /** The semitone above the computer keyboard's base C that `character` plays, either case, or std::nullopt. */
    [[nodiscard]] static std::optional<int> qwertySemitone(juce::juce_wchar character) noexcept;

    /** `base` moved by `octaves` octaves, clamped to 0..120 so a whole layout stays inside MIDI. */
    [[nodiscard]] static int shiftQwertyBase(int base, int octaves) noexcept;

    /** The computer keyboard's starting base note, C3. */
    static constexpr int qwertyDefaultBase = 60;

    /** The velocity every computer-keyboard note is played at. */
    static constexpr float qwertyVelocity = 100.0f / 127.0f;
```

- `qwertySemitone()` lowercases with `juce::CharacterFunctions::toLowerCase`, then maps `a`0 `w`1 `s`2 `e`3 `d`4 `f`5 `t`6 `g`7 `y`8 `h`9 `u`10 `j`11 `k`12 `o`13 `l`14 `p`15 `;`16.
- `shiftQwertyBase()` returns `juce::jlimit(0, 120, base + 12 * octaves)`.

### `PianoKeysComponent`

Public additions:

```cpp
    /** Turns computer-keyboard playing on or off; turning it off releases every note it holds. */
    void setQwertyEnabled(bool enabled);

    bool keyPressed(const juce::KeyPress& key) override;
    bool keyStateChanged(bool isKeyDown) override;
    void focusLost(FocusChangeType cause) override;
```

Private additions:

```cpp
    /** Releases every note the computer keyboard holds. */
    void releaseQwertyNotes();

    bool qwertyEnabled = false;
    int qwertyBase = KeyboardInput::qwertyDefaultBase;

    // Key code -> the note it started, so a release ends the note it began even after an octave shift.
    std::map<int, int> qwertyNotes;
```

- The constructor calls `setWantsKeyboardFocus(true)`; `mouseDown()` calls `grabKeyboardFocus()` first.
- `keyPressed()`: false when disabled; `z` / `x` set `qwertyBase = KeyboardInput::shiftQwertyBase(qwertyBase, ∓1)` and return true; a mapped character whose key code is not already in `qwertyNotes` calls `input.noteOn(qwertyBase + semitone, KeyboardInput::qwertyVelocity)` when the note is 0..127, stores it, and returns true; a mapped character already held returns true; anything else returns false.
- `keyStateChanged()`: every entry whose key code fails `juce::KeyPress::isKeyCurrentlyDown()` gets `input.noteOff()` and is erased; returns false.
- `focusLost()` and `setQwertyEnabled(false)` call `releaseQwertyNotes()`; the destructor calls it too.

### `KeyboardStripComponent`

Public: `/** Forwards to the keys. */ void setQwertyEnabled(bool enabled);`.

### Checkboxes

- [x] Add to `KeyboardInputTests` first, "the computer keyboard follows Ableton's layout": `a`→0, `W`→1, `k`→12, `;`→16, `q`→nullopt; and "an octave shift stays inside MIDI": `shiftQwertyBase(60, -1)` is 48, `shiftQwertyBase(0, -1)` is 0, `shiftQwertyBase(120, 1)` is 120.
- [x] Implement the statics, the key handling and the strip's forwarder.
- [x] Run the unit suite until green.
- [x] Append to `docs/human-documentation/src/Keyboard/PianoKeysComponent.md` "## Why computer-keyboard notes need focus" — "Playing only while the keys have focus leaves §10 navigation and text fields their keys everywhere else."
- [x] Commit `feat(keyboard): play the keys from the computer keyboard`.

## 2. The setting and its menu entry

### `UserSettingsManager`

After the console pair:

```cpp
    /** Whether the computer keyboard plays the keys in this wrapper; defaults to true standalone and false in a plugin. */
    [[nodiscard]] bool isQwertyNotesEnabled(bool standalone) const;

    /** Stores the computer-keyboard flag for one wrapper; nothing is written to disk. */
    void setQwertyNotesEnabled(bool standalone, bool enabled);
```

Members `bool qwertyNotesStandalone = true;` and `bool qwertyNotesPlugin = false;`, read and written under the JSON keys `"qwertyNotesStandalone"` and `"qwertyNotesPlugin"` beside `"consoleOpen"`.

### `PresetBrowserComponent`

- After `onOpenConsole`:

```cpp
    /**
        Fired when the menu's Computer Keyboard Notes entry is chosen.

        The entry appears only when this and isQwertyNotesEnabled are both wired, the same rule as onOpenConsole.
    */
    std::function<void()> onToggleQwertyNotes;

    /** Whether computer-keyboard notes are on, which highlights the entry. */
    std::function<bool()> isQwertyNotesEnabled;
```

- `const juce::String qwertyNotesId = "qwerty-notes";` beside `openConsoleId`.
- `rebuildMenu()` appends `{ "Computer Keyboard Notes", qwertyNotesId, {} }` after the console entry when both are wired, dispatches it to `onToggleQwertyNotes`, and ends with `menu->setSelectedId(isQwertyNotesEnabled && isQwertyNotesEnabled() ? qwertyNotesId : juce::String());`.

### `PluginEditor.cpp`

- A file-local `bool isStandalone(const juce::AudioProcessor& processor)` returning `processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone`.
- After building the strip: `keyboardStrip->setQwertyEnabled(UserSettingsManager::getInstance().isQwertyNotesEnabled(isStandalone(p)));`.
- `presetBrowser->isQwertyNotesEnabled` returns the setting for this wrapper; `presetBrowser->onToggleQwertyNotes` flips it, saves with `userSettings.save(getSettingsFile())`, and calls `keyboardStrip->setQwertyEnabled()` with the new value.

### Checkboxes

- [x] Add to `UserSettingsManagerTests` first: the defaults are true for standalone and false for a plugin, and both flags round-trip through save and load beside `consoleOpen`.
- [x] Add the settings pair, the menu entry and the editor wiring.
- [x] Run the unit suite until green.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Commit `feat(keyboard): a per-wrapper computer keyboard setting in the main menu`.
- [x] Tick this plan's boxes, set Status to finished, remove the ⛔ banner from plan 3 and mark it active.
