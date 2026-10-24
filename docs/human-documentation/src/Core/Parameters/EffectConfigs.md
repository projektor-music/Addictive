# EffectConfigs

## Related docs

- [`DomainStateConfigs`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md)
- [`EffectsPatch`](docs/human-documentation/src/Effects/Patch/EffectsPatch.md)
- [`ParameterScope`](docs/human-documentation/src/Core/Parameters/ParameterScope.md)
- [`docs/conventions.md` — Parameter, modulation & serialization architecture](docs/conventions.md)
- [Slot (effects)](docs/glossary.md#slot-effects), [Cable slot](docs/glossary.md#cable-slot)

## Role

The effects set's fixed layout: its frozen type and mode numbers, the slot table, and the patch's domain-state entries.

## Design reasoning

- Each type owns a contiguous run of slots, one per parameter set, so a slot is an identity and never a position.
- A new instance takes the lowest free set of its type, and nothing shifts to fill a gap (developer's decision, 2026-10-16 grilling).
- The type and mode numbers are frozen because a saved patch stores them.
- The entries are handed to `DomainStateConfigs` as plain `EntrySpec` data, so `DomainStateConfigs.h` includes this file and never the reverse.
- The type table sits in `EffectConfigsDetail` because a static member's initialiser cannot call a member function of its still-incomplete class.
- `slotCount == 58` and `maxCables == 464` are asserted so that a cap change is a deliberate edit, since both shape saved state.

## History & evolution

- Created 2026-10-16 by the effects set's patch-model plan, with the patch stored as domain state rather than in a bespoke `<EffectsPatch>` tree.

## Reference

- `EffectType`: the ten frozen type numbers, `None` included.
- One enum per type's mode or option (`ReverbMode`, `DelayMode`, `DelayTimeMode`, `DistortionMode`, `CompressorMode`, `DetectorSource`, `ChorusMode`, `FilterType`, `FilterSlope`) and per EQ band lane (`EqBandType`, `EqSlope`, `EqPlacement`).
- `EffectTypeInfo`: one type's ID prefix, display name, instance cap, node counts, addability and mode/option defaults.
- `EffectConfigsDetail::types`, `computeSlotCount()`: the table and its slot sum.
- `info()`, `firstSlot()`, `computeSlotCount()`, `slotCount`: table lookups.
- `typeOfSlot()`, `setOfSlot()`, `slotOf()`, `audioInSlot()`, `audioOutSlot()`: slot arithmetic.
- `instanceName()`, `instanceStem()`: a slot's display name and parameter-ID stem.
- `maxCables`, `outputCableIndex()`: the cable entry's size and the mute/solo index of one output cable slot.
- The ten entry IDs, the cable, position and view lane constants, `positionLimit`, `minZoom`/`maxZoom`, and the Audio In/Out default positions.
- `EntrySpec`, `entrySpecs()`: the ten entries as plain data.
- `eqBandDefault()`: one EQ band lane's default.

## Counts as an edit (2026-10-24)

- 2026-10-24: `fx_position` and `fx_view` do not count as an edit, because the developer found panning or zooming the canvas marking a preset modified wrong.

## Source files

**Documents this file:**
- [`src/Core/Parameters/EffectConfigs.h`](src/Core/Parameters/EffectConfigs.h)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Effects/Patch/EffectsPatch.h`](src/Effects/Patch/EffectsPatch.h)
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)

`fx_dist_dc` holds each distortion's DC Filter as domain state, on by default so old presets sound the same, because conventions make a boolean modulatable-only state with no APVTS slot (TODO 2026-10-18).

`FilterSlope` gained Slope6, Slope18, Slope36 and Slope48 appended after Slope24, so a saved patch keeps its slope numbers (TODO 2026-10-18).
