# EffectParameterSpecs

## Related docs

- [`EffectConfigs`](docs/human-documentation/src/Core/Parameters/EffectConfigs.md)
- [`DelayTimeMapping`](docs/human-documentation/src/Core/Parameters/DelayTimeMapping.md)
- [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md)
- [`ParameterFormats`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md)
- [`docs/conventions.md` — Parameter, modulation & serialization architecture](docs/conventions.md)

## Role

Every effect type's parameter table, compact-face list, and the effect and cable-gain parameter IDs.

## Design reasoning

- Each instance owns its type's own named parameters (`reverb3_decay`), because the developer wants effects fully automatable under names a host user can read.
- Generic `fxN_pK` blocks were rejected for that reason (2026-10-16 grilling).
- Each table's order is frozen, because modulation targets index a row by its position.
- Modes, types, slopes and other set-and-forget choices are not here: they are domain state, neither automatable nor modulatable.
- A cable gain runs from −60 dB (silence) to +6 dB, default 0 dB.
- The delay's Time rows are 0..1 so switching time mode keeps one automation lane.
- Every effect plan reads its ranges from here and never re-declares one.

## History & evolution

- Created 2026-10-16 by the effects set's parameters plan, with the seven tables as written there.

## Reference

- `EffectParameterSpec`: one row's key, name, unit, range, step, skew centre, default and delay-time flag.
- `noSkew`: the skew-centre value meaning a linear range.
- `specsFor()`, `faceParametersFor()`, `indexOf()`: one table per type, its face rows, and a key's row.
- `parameterId()`, `parameterName()`: one row's ID and display name for a slot.
- `cableGainId()`, `cableGainName()`, `nodeName()`: one cable end's ID and display name, and a node's label.
- The `cableGain*` constants: the range every cable end shares.

## Source files

**Documents this file:**
- [`src/Core/Parameters/EffectParameterSpecs.h`](src/Core/Parameters/EffectParameterSpecs.h)
- [`src/Core/Parameters/EffectParameterSpecs.cpp`](src/Core/Parameters/EffectParameterSpecs.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EffectConfigs.h`](src/Core/Parameters/EffectConfigs.h)
- [`src/Core/Parameters/DelayTimeMapping.h`](src/Core/Parameters/DelayTimeMapping.h)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterFormats.h`](src/Core/Parameters/ParameterFormats.h)
