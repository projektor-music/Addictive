# PianoKeysComponent

Source: [`PianoKeysComponent.h`](src/Keyboard/PianoKeysComponent.h) · [`PianoKeysComponent.cpp`](src/Keyboard/PianoKeysComponent.cpp)

## Why the keys start at C0 and never stretch

Middle C is C3 as in Ableton, so C0 keeps the bass octaves in reach, and a fixed key width keeps the keys the same size to aim at.

## Why computer-keyboard notes need focus

Playing only while the keys have focus leaves §10 navigation and text fields their keys everywhere else.

## Why the scale marker never blocks a key

The developer chose a scale highlight as a visual guide only, so an unmarked key that stays silent never reads as broken.

## Keys fill the strip (2026-10-03)

`resized()` settles the key widths: the config's, or wider so every key from the lowest note up to MIDI 127 fills the bounds, because the developer wants the strip full even at maximum width.

## Computer keyboard moved out (2026-10-03)

The QWERTY code moved to `QwertyNoteInput`, because notes should play whenever the editor has focus, not only while the keys do.

## A marker replaces dimming (2026-10-04)

Keys inside the scale carry a blue bar along their top instead of the rest being dimmed, because black keys are already dark, so dimming them showed nothing.
