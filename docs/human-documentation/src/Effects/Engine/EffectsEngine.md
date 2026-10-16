# EffectsEngine

## Related docs

- [`CableGainProcessor`](docs/human-documentation/src/Effects/Engine/CableGainProcessor.md)
- [`EffectProcessorFactory`](docs/human-documentation/src/Effects/Engine/EffectProcessorFactory.md)
- [`EffectsPatch`](docs/human-documentation/src/Effects/Patch/EffectsPatch.md)
- [Reconcile](docs/glossary.md#reconcile)

## Role

Renders the effects patch through a `juce::AudioProcessorGraph` reconciled from the patch.

## Design reasoning

- The graph is a derived render target, rebuilt from the patch and never edited any other way.
- The processor renders in sub-blocks that end on every modulation-chunk boundary, so an effect reads each chunk's modulated values and a render stays identical at any host buffer size.
- Reconciling runs on the message thread, from a 30 Hz timer when the occupied or cable entry changes, and synchronously after a load or reset made on the message thread.
- The cable runtime is swapped under a spin lock the audio thread only try-locks, because a rebuild must never block the audio thread.
- The new cable runtime is swapped in before any node is removed, so the audio thread never holds a pointer to a removed gain node.
- A mono host buffer runs through the graph as dual mono.

## History & evolution

- Created 2026-10-16 by the effects set's engine plan.

## Reference

- `prepare()`, `process()`, `reconcileNow()`, `getLatencySamples()`, `onLatencyChanged`: the public surface.
- Private: `CableRuntime`, `timerCallback()`, `effectNode()`, `cableNode()`, `updateSoloSilencing()`, the four references, the context, the graph, the scratch buffer, the cable runtime and its lock, and the two entry handles and versions.

## Source files

**Documents this file:**
- [`src/Effects/Engine/EffectsEngine.h`](src/Effects/Engine/EffectsEngine.h)
- [`src/Effects/Engine/EffectsEngine.cpp`](src/Effects/Engine/EffectsEngine.cpp)

**Related — source for files this doc refers to:**
- [`src/Effects/Patch/EffectsPatch.h`](src/Effects/Patch/EffectsPatch.h)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
