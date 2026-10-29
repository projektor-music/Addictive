# ManualAnchors

Source: [`ManualAnchors.h`](src/Manual/ManualAnchors.h), [`ManualAnchors.cpp`](src/Manual/ManualAnchors.cpp)

## Why every hand-written anchor lives in one header

One list lets the coverage test check every anchor against the manual, so a typo fails a test instead of silently leaving an element undocumented.

- 2026-10-23: `presetBrowserName` anchors the browser's inline name field.

**`insertSlotMenu` (2026-10-29).** The insert slot's new menu button has its own manual entry.
