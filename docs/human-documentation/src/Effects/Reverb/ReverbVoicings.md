# ReverbVoicings

## Related docs

- [`ReverbCore`](docs/human-documentation/src/Effects/Reverb/ReverbCore.md)
- [Tonality voicing](docs/glossary.md#tonality-voicing)

## Role

The reverb's mode shapes, tonality voicings, Shimmer intervals and tap envelopes.

## Design reasoning

- Modes with tailored tonalities follow the developer's reference, MTurboReverb, but simpler (2026-10-16 grilling).
- A tonality sets internal colour, the decay curve's shape and the reflections, and never moves a visible parameter (2026-10-16 grilling).
- Shimmer runs on Hall's lines, and Gated and Reverse carry a tap envelope instead of a space shape.

## History & evolution

- Created 2026-10-17 by the effects set's Reverb plan with the six space modes.
- The reverb special-modes plan added Shimmer, Gated and Reverse on 2026-10-17, ending the fallback of those modes to Hall.

## Reference

- `ReverbModeShape`, `ReverbVoicing`, `ShimmerVoicing`, `TapVoicing`, `shape()`, `tonalityCount()`, `voicing()`, `shimmerVoicing()`, `tapVoicing()`, `tapEnvelope()`, `maxLineSeconds`.

## Source files

**Documents this file:**
- [`src/Effects/Reverb/ReverbVoicings.h`](src/Effects/Reverb/ReverbVoicings.h)
- [`src/Effects/Reverb/ReverbVoicings.cpp`](src/Effects/Reverb/ReverbVoicings.cpp)
