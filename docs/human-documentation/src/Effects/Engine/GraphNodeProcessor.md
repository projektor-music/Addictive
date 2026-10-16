# GraphNodeProcessor

## Related docs

- [`EffectProcessor`](docs/human-documentation/src/Effects/Engine/EffectProcessor.md)
- [`CableGainProcessor`](docs/human-documentation/src/Effects/Engine/CableGainProcessor.md)

## Role

The `juce::AudioProcessor` surface a graph node never uses, answered once for every node type.

## Design reasoning

- Every node in the effects graph is an `AudioProcessor` that has no editor, programs or state of its own, so that boilerplate lives in one place.

## History & evolution

- Created 2026-10-16 by the effects set's engine plan.

## Reference

- The constructor takes the node's buses; every other member is a fixed answer to a JUCE override.

## Source files

**Documents this file:**
- [`src/Effects/Engine/GraphNodeProcessor.h`](src/Effects/Engine/GraphNodeProcessor.h)
- [`src/Effects/Engine/GraphNodeProcessor.cpp`](src/Effects/Engine/GraphNodeProcessor.cpp)
