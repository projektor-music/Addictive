# DelayTimeMapping

## Related docs

- [`EffectParameterSpecs`](docs/human-documentation/src/Core/Parameters/EffectParameterSpecs.md)
- [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md)
- [`ParameterFormats`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md)
- [Mode cell](docs/glossary.md#mode-cell)

## Role

What a delay's 0..1 Time value means in each time mode, with its text format and parser.

## Design reasoning

- Time is one 0..1 parameter whose meaning follows the instance's time mode, so switching mode keeps one automation lane.
- Milliseconds, samples and hertz each map through a skewed range centred on 250 ms, 256 samples and 220 Hz.
- Synced picks one of 21 divisions from 1/64T to 4 Bars.
- Every mode clamps to 8 seconds, which is what the delay's buffer is sized from.
- The registry reads the mode through a mode cell, because parameters exist before domain state does.

## History & evolution

- Created 2026-10-16 by the effects set's parameters plan.

## Reference

- `minMs`/`maxMs`/`centreMs`, `minSamples`/`maxSamples`/`centreSamples`, `minHz`/`maxHz`/`centreHz`: each mode's range.
- `maxSeconds`: the longest delay any mode produces.
- `Division`, `divisionCount`, `divisions()`, `divisionIndex()`: the synced divisions and which one a value selects.
- `seconds()`: a value's delay in seconds in one mode.
- `format()`, `parse()`: a value's text in one mode, and back.

## Source files

**Documents this file:**
- [`src/Core/Parameters/DelayTimeMapping.h`](src/Core/Parameters/DelayTimeMapping.h)
- [`src/Core/Parameters/DelayTimeMapping.cpp`](src/Core/Parameters/DelayTimeMapping.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/EffectParameterSpecs.h`](src/Core/Parameters/EffectParameterSpecs.h)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterFormats.h`](src/Core/Parameters/ParameterFormats.h)

`normalisedForMs()` inverts the Milliseconds curve so the Delay Visualizer can draw on the Time knob's own scale.
