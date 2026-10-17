# ChorusEffect

## Related docs

- [`ChorusCore`](docs/human-documentation/src/Effects/Chorus/ChorusCore.md)
- [`EffectProcessor`](docs/human-documentation/src/Effects/Engine/EffectProcessor.md)

## Role

The chorus processor.

## Design reasoning

- It seeds the core's drift with its slot, so each instance drifts differently yet every render of a patch matches.
- Multi's voice count is domain state in the option, not a parameter (2026-10-16 grilling).

## History & evolution

- Created 2026-10-17 by the effects set's Chorus plan.

## Reference

- `settingsFrom()`, `prepareEffect()`, `processEffect()`.

## Source files

**Documents this file:**
- [`src/Effects/Chorus/ChorusEffect.h`](src/Effects/Chorus/ChorusEffect.h)
- [`src/Effects/Chorus/ChorusEffect.cpp`](src/Effects/Chorus/ChorusEffect.cpp)
