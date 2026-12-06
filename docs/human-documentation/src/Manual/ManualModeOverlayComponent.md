# ManualModeOverlayComponent

Source: [`ManualModeOverlayComponent.h`](src/Manual/ManualModeOverlayComponent.h), [`ManualModeOverlayComponent.cpp`](src/Manual/ManualModeOverlayComponent.cpp)

## Why one overlay rather than a mode flag on every control

One overlay above every panel intercepts what manual mode intercepts, so no control has to know manual mode exists.

## Performance (2026-10-05)

- A hover change repaints only the two outlines it changed, because a full repaint repainted the whole editor beneath the overlay.

## Right-click (2026-10-05)

- A right-click only closes the tooltip because the developer wanted it to, so chrome's own entries are reached by Alt+Enter.

## Floating windows occlude outlines (2026-10-24)

- 2026-10-24: an outline skips the area of every floating window in front of it and is dropped when fully covered, because the developer saw outlines drawn over windows that hid their components.

Since 2026-12-06 chapters outline too and a click toggles the shown entry, because the developer found entries that opened with no outline and could not be closed by clicking again.
