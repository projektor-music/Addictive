# ReverbVoicings

## Related docs

- [`ReverbCore`](docs/human-documentation/src/Effects/Reverb/ReverbCore.md)
- [Tonality voicing](docs/glossary.md#tonality-voicing)

## Role

The reverb's mode shapes and tonality voicings.

## Design reasoning

- Modes with tailored tonalities follow the developer's reference, MTurboReverb, but simpler (2026-10-16 grilling).
- A tonality sets internal colour, the decay curve's shape and the reflections, and never moves a visible parameter (2026-10-16 grilling).
- Until Shimmer, Gated and Reverse are built, those modes fall back to Hall's shape and voicings.

## History & evolution

- Created 2026-10-17 by the effects set's Reverb plan.

## Reference

- `ReverbModeShape`, `ReverbVoicing`, `shape()`, `tonalityCount()`, `voicing()`, `maxLineSeconds`.

## Source files

**Documents this file:**
- [`src/Effects/Reverb/ReverbVoicings.h`](src/Effects/Reverb/ReverbVoicings.h)
- [`src/Effects/Reverb/ReverbVoicings.cpp`](src/Effects/Reverb/ReverbVoicings.cpp)
