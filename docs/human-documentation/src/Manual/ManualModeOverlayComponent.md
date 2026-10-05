# ManualModeOverlayComponent

Source: [`ManualModeOverlayComponent.h`](src/Manual/ManualModeOverlayComponent.h), [`ManualModeOverlayComponent.cpp`](src/Manual/ManualModeOverlayComponent.cpp)

## Why one overlay rather than a mode flag on every control

One overlay above every panel intercepts what manual mode intercepts, so no control has to know manual mode exists.

## Performance (2026-10-05)

- A hover change repaints only the two outlines it changed, because a full repaint repainted the whole editor beneath the overlay.
