# DelayEffect

## Related docs

- [`DelayCore`](docs/human-documentation/src/Effects/Delay/DelayCore.md)
- [`EffectProcessor`](docs/human-documentation/src/Effects/Engine/EffectProcessor.md)

## Role

The delay processor.

## Design reasoning

- Time is one 0..1 lane whose meaning follows the time mode, so switching mode keeps one automation lane (2026-10-16 grilling).
- The time mode is set-and-forget domain state, because switching discrete choices live is a recipe for strange clicks and edge cases (developer, 2026-10-16 grilling).

## History & evolution

- Created 2026-10-17 by the effects set's Delay plan.

## Reference

- `settingsFrom()`, `prepareEffect()`, `processEffect()`.

## Source files

**Documents this file:**
- [`src/Effects/Delay/DelayEffect.h`](src/Effects/Delay/DelayEffect.h)
- [`src/Effects/Delay/DelayEffect.cpp`](src/Effects/Delay/DelayEffect.cpp)
