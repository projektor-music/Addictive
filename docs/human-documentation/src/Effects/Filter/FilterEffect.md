# FilterEffect

## Related docs

- [`SvfCore`](docs/human-documentation/src/Effects/Dsp/SvfCore.md)
- [`EffectProcessor`](docs/human-documentation/src/Effects/Engine/EffectProcessor.md)

## Role

The clean Filter effect.

## Design reasoning

- The demo Filter is the clean SVF; ladder, Sallen-Key, complex and morphing filters are separate later effects (developer, 2026-10-16).
- Resonance 0 % is Butterworth, and 24 dB cascades the fourth-order Butterworth pair with resonance on the sharper stage.
- The cutoff glides in log frequency across each sub-block, with coefficients every 4 samples, so modulation stays smooth and cheap.
- Drive is skipped exactly at 0 dB, so the default Filter is linear.

## History & evolution

- Created 2026-10-16 by the effects set's Filter plan.

## Reference

- `stageSetup()`, `stageCount()`, `stageGainDb()`: the stage layout the Visualizer shares.
- `prepareEffect()`, `processEffect()`.
- Private: `Parameter`, `targetLogCutoff()`, the stages and smoothed values.

## Source files

**Documents this file:**
- [`src/Effects/Filter/FilterEffect.h`](src/Effects/Filter/FilterEffect.h)
- [`src/Effects/Filter/FilterEffect.cpp`](src/Effects/Filter/FilterEffect.cpp)

The display reads Drive as its gain on a -6 dBFS signal, `tanh(g x 0.5) / 0.5`, and exactly 1 at 0 dB where the processor skips the shaper.

Low Pass and High Pass gained 6, 18, 36 and 48 dB slopes, run as up to four Butterworth SVF stages with a one-pole stage ahead at 6 and 18 dB, and a stored slope a type does not offer runs as the nearest one it does (TODO 2026-10-18).
