# QwertyNoteInput

## Related docs

- [`docs/human-documentation/src/Keyboard/KeyboardInput.md`](docs/human-documentation/src/Keyboard/KeyboardInput.md)
- [`docs/human-documentation/src/PluginEditor.md`](docs/human-documentation/src/PluginEditor.md)
- [`docs/glossary.md#qwerty-mode`](docs/glossary.md#qwerty-mode)

## Role

Plays notes from the computer keyboard, in Ableton's layout, for any key that reaches the editor.

## Design reasoning

- A `juce::KeyListener` on the editor rather than key handling on the keys, so notes play whichever child has focus while a text field still takes its typing.
- A key with Ctrl, Alt or Command held is never a note, so editor shortcuts keep working.
- A 30ms poll releases a held note whose key is no longer down, so losing window focus mid-note cannot leave it stuck.

## History & evolution

- 2026-10-03: moved out of `PianoKeysComponent`, where notes only played while the keys had focus, when the toggle moved from the main menu to the voice section.

## Reference

- `QwertyNoteInput(KeyboardInput&)` — holds the input the notes go to.
- `~QwertyNoteInput()` — releases every held note.
- `setEnabled(bool)` / `isEnabled()` — turns playing on or off; off releases every held note.
- `keyPressed(const KeyPress&, Component*)` — starts a note or shifts the octave, consuming only the keys it uses.
- `keyStateChanged(bool, Component*)` — releases lifted keys, never consuming the event.
- `releasePollMs` — the 30ms release poll.
- `timerCallback()` — releases lifted keys and stops once none are held.
- `releaseLiftedKeys()` — releases every held note whose key is no longer down.
- `releaseAll()` — releases every held note and stops the poll.
- `input`, `enabled`, `base`, `heldNotes` — the target, the switch, the octave base, and key code to started note.

## Source files

**Documents this file:**
- [`src/Keyboard/QwertyNoteInput.h`](src/Keyboard/QwertyNoteInput.h)
- [`src/Keyboard/QwertyNoteInput.cpp`](src/Keyboard/QwertyNoteInput.cpp)

**Related — source for files this doc refers to:**
- [`src/Keyboard/KeyboardInput.h`](src/Keyboard/KeyboardInput.h)
- [`src/Keyboard/PianoKeysComponent.h`](src/Keyboard/PianoKeysComponent.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
