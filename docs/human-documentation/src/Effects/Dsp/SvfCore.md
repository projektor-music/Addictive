# SvfCore

## Related docs

- [`FilterEffect`](docs/human-documentation/src/Effects/Filter/FilterEffect.md)
- [SVF core](docs/glossary.md#svf-core)

## Role

One channel of Simper's linear trapezoidal state-variable filter, every response from one structure.

## Design reasoning

- The SVF was chosen over RBJ biquads because it stays stable under audio-rate cutoff modulation.
- Its digital response has an exact closed form, so the curves the Visualizers draw are the filter itself.
- setup() and magnitudeDb() share one coefficient function, so the drawn curve can never drift from the sound.

## History & evolution

- Created 2026-10-16 by the effects set's Filter plan.

## Reference

- `Response`, `reset()`, `setup()`, `process()`, `magnitudeDb()`.
- Private: `Coefficients`, `coefficientsFor()`, the mixing and integrator state.

## Source files

**Documents this file:**
- [`src/Effects/Dsp/SvfCore.h`](src/Effects/Dsp/SvfCore.h)
- [`src/Effects/Dsp/SvfCore.cpp`](src/Effects/Dsp/SvfCore.cpp)

`response()` exposes the complex response so the Filter Visualizer can blend dry and filtered paths with their phase.
