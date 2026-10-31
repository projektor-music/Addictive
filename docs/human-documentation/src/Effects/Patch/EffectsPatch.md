# EffectsPatch

## Related docs

- [`EffectConfigs`](docs/human-documentation/src/Core/Parameters/EffectConfigs.md)
- [`DomainStateRegistry`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md)
- [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md)
- [`docs/conventions.md` — Parameter, modulation & serialization architecture](docs/conventions.md)
- [Slot (effects)](docs/glossary.md#slot-effects), [Cable slot](docs/glossary.md#cable-slot)

## Role

The effects patch's message-thread API: which instances exist, where they sit, how they are cabled, and their set-and-forget choices.

## Design reasoning

- The patch is stored as domain-state entries because domain state already serializes, and a second serialized home would be a second write path.
- A cable's gains, mute and solo belong to the cable slot at each node end, so closing a gap in the cable list moves nothing a host or modulator points at.
- Every node has 8 cable slots, and a connection takes the lowest free one at each end.
- At most one cable is soloed patch-wide, and soloing one clears every other.
- Removing an instance resets everything it owned, as the harmonic inserts already do.
- Audio In and Audio Out always exist and cannot be removed.

## History & evolution

- Created 2026-10-16 by the effects set's patch-model plan; a bespoke `<EffectsPatch>` tree was rejected for the second-write-path reason above.

## Reference

- `NodeRef`, `Cable`, `ConnectResult`: a node, a live cable, and why a connection was or was not made.
- `isOccupied()`, `getOccupiedSlots()`, `getInstanceCount()`, `canAdd()`, `add()`, `remove()`, `removeAll()`: instances.
- `getPosition()`, `setPosition()`, `moveBy()`: canvas positions.
- `isBypassed()`/`setBypassed()`, `getMode()`/`setMode()`, `getOption()`/`setOption()`, `getEqBand()`/`setEqBand()`: per-instance choices.
- `getCableCount()`, `getCable()`, `canConnect()`, `connect()`, `disconnect()`, `getCablesAt()`: cables.
- `isMuted()`/`setMuted()`, `isSoloed()`/`setSoloed()`: per-cable mute and exclusive solo.
- `getViewPan()`, `getViewZoom()`, `setView()`: the canvas view.
- `parameterIdsOf()`, `cableGainParameterId()`: the parameter IDs a slot or cable end owns, read from `EffectParameterSpecs`.
- Private: `isValidNode()`, `lowestFreeCable()`, `reaches()`, `writeCable()`, `resetParameter()`, `resetCableEnd()`, `isValidSlot()`, `restoreDefault()`, the two registry references and the ten entry handles.

## Source files

**Documents this file:**
- [`src/Effects/Patch/EffectsPatch.h`](src/Effects/Patch/EffectsPatch.h)
- [`src/Effects/Patch/EffectsPatch.cpp`](src/Effects/Patch/EffectsPatch.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EffectConfigs.h`](src/Core/Parameters/EffectConfigs.h)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/Core/Parameters/EffectParameterSpecs.h`](src/Core/Parameters/EffectParameterSpecs.h)

`isDcFilterOn()` and `setDcFilterOn()` hold a distortion's DC Filter, reset to on by `add()` and `remove()` beside the EQ band resets (TODO 2026-10-18).

- 2026-10-23: \`onInstanceRemoved\` lets the processor forget a removed slot's preset name, so a reused slot never shows it.

**`onCableDisconnected` (2026-10-29).** `disconnect()` reports the cable it removed, including each one `remove()` drops, so the processor can remove the modulation on that cable's targets before a later cable reuses its cable slot.

The distortion's three filter toggles restore to on together, on add and on remove.
