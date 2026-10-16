# CableGainProcessor

## Related docs

- [`EffectsEngine`](docs/human-documentation/src/Effects/Engine/EffectsEngine.md)
- [`GraphNodeProcessor`](docs/human-documentation/src/Effects/Engine/GraphNodeProcessor.md)
- [Cable gain node](docs/glossary.md#cable-gain-node)

## Role

One cable's zero-latency gain node: source volume x destination gain x mute x solo silencing, ramped across each sub-block.

## Design reasoning

- Each cable is its own graph node, so a cable's gains apply where the graph sums rather than inside either effect.
- A gain at or below −60 dB at either end is silence.
- Unity at both ends is skipped, so the default patch passes its input through bit for bit.
- The node remembers the cable it was built for, so a reconcile can tell a reused cable slot from a stale node.

## History & evolution

- Created 2026-10-16 by the effects set's engine plan.

## Reference

- `prepareToPlay()`, `processBlock()`: start the ramp at the current gain, then ramp per sub-block.
- `setSilenced()`: the engine's solo silencing, set before the graph runs.
- `targetGain()`, `getCable()`: the gain this sub-block ramps to, and the cable the node was built for.
- Private: the cable, the three reads, the silenced flag and the last gain.

## Source files

**Documents this file:**
- [`src/Effects/Engine/CableGainProcessor.h`](src/Effects/Engine/CableGainProcessor.h)
- [`src/Effects/Engine/CableGainProcessor.cpp`](src/Effects/Engine/CableGainProcessor.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EffectParameterSpecs.h`](src/Core/Parameters/EffectParameterSpecs.h)
