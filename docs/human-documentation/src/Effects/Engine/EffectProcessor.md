# EffectProcessor

## Related docs

- [`GraphNodeProcessor`](docs/human-documentation/src/Effects/Engine/GraphNodeProcessor.md)
- [`EffectContext`](docs/human-documentation/src/Effects/Engine/EffectContext.md)
- [`PassThroughEffect`](docs/human-documentation/src/Effects/Engine/PassThroughEffect.md)

## Role

The base every effect derives: its reads, its bypass and its latency, so an effect writes only its DSP.

## Design reasoning

- An effect reads its parameters once per sub-block through the router's voiceless column, because effects have no voices.
- Bypass crossfades over one sub-block so engaging it never clicks.
- The dry path is delayed by the effect's own latency, so a bypassed effect stays time-aligned with the graph's compensation.
- Audio In still gets one input bus, because the graph's input node feeds it.

## History & evolution

- Created 2026-10-16 by the effects set's engine plan.

## Reference

- `getName()`, `prepareToPlay()`, `processBlock()`: the final JUCE surface.
- `prepareEffect()`, `processEffect()`, `getEffectLatency()`: what a derived effect implements.
- `parameter()`, `mode()`, `option()`, `getEffectSampleRate()`, `context`: what a derived effect reads.
- Private: `busesFor()`, the slot, the bypass flag and read, the parameter reads, the mode and option pointers, the dry buffer and delay line, the latency and the bypass mix.

## Source files

**Documents this file:**
- [`src/Effects/Engine/EffectProcessor.h`](src/Effects/Engine/EffectProcessor.h)
- [`src/Effects/Engine/EffectProcessor.cpp`](src/Effects/Engine/EffectProcessor.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EffectParameterSpecs.h`](src/Core/Parameters/EffectParameterSpecs.h)
- [`src/Modulation/ModulationTargets.h`](src/Modulation/ModulationTargets.h)
