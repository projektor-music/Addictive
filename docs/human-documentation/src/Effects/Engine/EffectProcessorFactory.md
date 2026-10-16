# EffectProcessorFactory

## Related docs

- [`EffectProcessor`](docs/human-documentation/src/Effects/Engine/EffectProcessor.md)
- [`PassThroughEffect`](docs/human-documentation/src/Effects/Engine/PassThroughEffect.md)
- [`EffectsEngine`](docs/human-documentation/src/Effects/Engine/EffectsEngine.md)

## Role

Builds a slot's processor for its type.

## Design reasoning

- One case per type, so each effect plan replaces exactly its own line.

## History & evolution

- Created 2026-10-16 by the effects set's engine plan.

## Reference

- `create()`: a slot's processor.

## Source files

**Documents this file:**
- [`src/Effects/Engine/EffectProcessorFactory.h`](src/Effects/Engine/EffectProcessorFactory.h)
- [`src/Effects/Engine/EffectProcessorFactory.cpp`](src/Effects/Engine/EffectProcessorFactory.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EffectConfigs.h`](src/Core/Parameters/EffectConfigs.h)
