# NavigationOverlayComponent

The one overlay drawing the navigation ring, built 2026-10-04.

## Design

- One overlay draws the selection, so no widget carries focus paint code.
- The developer chose `Color_1` while navigating and a new dark-blue `Color_2`, thicker, while adjusting, so the two modes differ by shape as well as color.
- A movement watcher on the target repaints the ring whenever the target or an ancestor moves, so a scrolling viewport carries it.


## Inside ring for a root region (2026-10-04)

A root region's ring is drawn inside its bounds, because the regions reach the window's edge where an outside ring is cut off.


## Ring clipped to viewports (2026-10-04)

The ring is clipped to every viewport above its target, widened by the ring's reach, so a stop scrolled out of view never draws over its neighbours.
