# KeyboardStripComponent

Source: [`KeyboardStripComponent.h`](src/Keyboard/KeyboardStripComponent.h) · [`KeyboardStripComponent.cpp`](src/Keyboard/KeyboardStripComponent.cpp)

## Why the side sections never scale

The developer wanted only the keys' section to change width, with keys disappearing behind the right-hand controls rather than shrinking.

## The caption key (2026-10-03)

The strip passes `getScaleCaptionKey()` to its scale section.

## The keyboard toggle (2026-10-03)

`setQwertyEnabled()` shows the state in the voice section's toggle, and `onQwertyToggled` reports a user flip to the editor.

## Even margins around the scale divider (2026-10-04)

`resized()` keeps the config's section gap clear on both sides of the scale divider, so the space there matches the 6px to the strip's right edge.

## Keyboard navigation (2026-10-04)

- A navigation level; the developer chose to leave the piano keys out of it, since playing from the computer keyboard is the QWERTY toggle's job.
- The level carries a Title Case title, which a screen reader announces as the group's name.
