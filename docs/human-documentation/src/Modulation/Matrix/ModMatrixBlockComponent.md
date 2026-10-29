# ModMatrixBlockComponent

## Design reasoning

- Mirrors the parameter popup's modulator row, the developer's choice over a minimal block or one with an enable toggle.
- Its own class rather than the row reused, because the tab, the arc and the popup are separate implementations over one model (§4.4 I8).

## Source files

**Documents this file:**
- [`src/Modulation/Matrix/ModMatrixBlockComponent.h`](src/Modulation/Matrix/ModMatrixBlockComponent.h)
- [`src/Modulation/Matrix/ModMatrixBlockComponent.cpp`](src/Modulation/Matrix/ModMatrixBlockComponent.cpp)

**Bound to its occurrence (2026-10-29).** A block addresses its assignment by (source, target, occurrence), names a later copy "<modulator> #n" at Main 11 so "Mod Wheel #2" fits, and flips polarity through `setAssignmentBipolar()` so it never touches another copy.
