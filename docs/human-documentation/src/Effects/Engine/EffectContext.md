# EffectContext

## Related docs

- [`EffectProcessor`](docs/human-documentation/src/Effects/Engine/EffectProcessor.md)
- [`EffectsEngine`](docs/human-documentation/src/Effects/Engine/EffectsEngine.md)

## Role

What every effect processor reads besides its own parameters: the router, domain state, tempo and last-triggered note.

## Design reasoning

- One struct handed to every processor, so a new shared read is one field rather than a constructor change on every effect.
- The last-triggered note comes from the generator because the filter's key tracking has no voice of its own.

## History & evolution

- Created 2026-10-16 by the effects set's engine plan.

## Reference

- `router`, `domainState`, `tempo`, `lastNote`: the four shared reads.

## Source files

**Documents this file:**
- [`src/Effects/Engine/EffectContext.h`](src/Effects/Engine/EffectContext.h)

**Related — source for files this doc refers to:**
- [`src/Modulation/ModulationRouter.h`](src/Modulation/ModulationRouter.h)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Core/Timing/TempoSource.h`](src/Core/Timing/TempoSource.h)
