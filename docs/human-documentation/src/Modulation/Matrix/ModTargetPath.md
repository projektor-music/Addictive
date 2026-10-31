# ModTargetPath

Source: [`src/Modulation/Matrix/ModTargetPath.h`](src/Modulation/Matrix/ModTargetPath.h), [`src/Modulation/Matrix/ModTargetPath.cpp`](src/Modulation/Matrix/ModTargetPath.cpp)

## Why it exists

One function decides where every modulation target sits, so the add-parameter menu and a Mod Matrix card's name cannot disagree.

## Design decisions

- The menu opens on five top folders, Generate, Mix, Effect, Assign and Modulation, preparing for the dynamic plugin where every section is user-filled (developer, 2026-10-29).
- A card name skips the top folder and the grouping folders "Inserts" and "Cables", one level per line (developer, 2026-10-29).
- A cable is listed only while it exists, named "<source instance> > <destination instance>" with the leaves Source Gain, Destination Gain, Mute and Solo (developer, 2026-10-29).
- `effectSlotOf()` is public because the menu needs a target's slot to decide whether it is reachable.

## History & evolution

- 2026-10-29: created from `ModMatrixTargetMenu`'s `sectionOf()` and `effectSlotOf()`, which it replaced.

**2026-10-31:** Generator targets are routed through their generator-1 number and named "Overtone Generator N".
