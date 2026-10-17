# EqEffect

## Related docs

- [`EqBand`](docs/human-documentation/src/Effects/Eq/EqBand.md)
- [`EffectProcessor`](docs/human-documentation/src/Effects/Engine/EffectProcessor.md)

## Role

The eight-band EQ processor.

## Design reasoning

- Type, slope, placement and enabled are domain state per band while Frequency, Gain and Q are parameters, and Output and Gain Scale are global (2026-10-16 grilling).
- Dynamic EQ and linear phase are not built (2026-10-16 grilling).
- A steady band sets up once per sub-block and only a gliding one every four samples, which keeps eight bands cheap.
- A band moving placement resets, since its state belongs to the old channel.

## History & evolution

- Created 2026-10-17 by the effects set's EQ plan.

## Reference

- `prepareEffect()`, `processEffect()`.
- Private: `targetSettings()`, `laneValue()`, the bands, glides and lane pointers.

## Source files

**Documents this file:**
- [`src/Effects/Eq/EqEffect.h`](src/Effects/Eq/EqEffect.h)
- [`src/Effects/Eq/EqEffect.cpp`](src/Effects/Eq/EqEffect.cpp)
