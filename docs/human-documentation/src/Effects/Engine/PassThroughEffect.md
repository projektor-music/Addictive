# PassThroughEffect

## Related docs

- [`EffectProcessor`](docs/human-documentation/src/Effects/Engine/EffectProcessor.md)
- [`EffectProcessorFactory`](docs/human-documentation/src/Effects/Engine/EffectProcessorFactory.md)

## Role

Leaves its input untouched: Audio In, Audio Out, and every effect type its own plan has not built yet.

## Design reasoning

- Every type renders as a pass-through until its plan lands, so the graph and routing were testable before any DSP existed.

## History & evolution

- Created 2026-10-16 by the effects set's engine plan.

## Reference

- `prepareEffect()`, `processEffect()`: both do nothing.

## Source files

**Documents this file:**
- [`src/Effects/Engine/PassThroughEffect.h`](src/Effects/Engine/PassThroughEffect.h)
- [`src/Effects/Engine/PassThroughEffect.cpp`](src/Effects/Engine/PassThroughEffect.cpp)
