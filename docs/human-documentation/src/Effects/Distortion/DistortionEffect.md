# DistortionEffect

## Related docs

- [`DistortionShapers`](docs/human-documentation/src/Effects/Distortion/DistortionShapers.md)
- [`EffectProcessor`](docs/human-documentation/src/Effects/Engine/EffectProcessor.md)
- [`UserSettingsManager`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md)

## Role

The twelve-mode distortion processor.

## Design reasoning

- Oversampling is per element type, so the distortion reads its own machine setting, `distortionOversamplingFactor`, when it prepares (vision section 18).
- Polyphase IIR half-bands at integer latency keep the latency reportable, so the graph compensates it and the dry path is delayed to match.
- Overdrive is modelled as a clean low path plus a clipped high path, because that keeps its dynamics and its mid hump.
- The pre and post cuts are fixed 12 dB per octave (2026-10-16 grilling).

## History & evolution

- Created 2026-10-17 by the effects set's Distortion plan.

## Reference

- `prepareEffect()`, `processEffect()`, `getEffectLatency()`.
- Private: `shape()`, the oversampler, dry delay, filters and the stateful modes' state.

## Source files

**Documents this file:**
- [`src/Effects/Distortion/DistortionEffect.h`](src/Effects/Distortion/DistortionEffect.h)
- [`src/Effects/Distortion/DistortionEffect.cpp`](src/Effects/Distortion/DistortionEffect.cpp)

Bias is now added before Drive instead of after it, so its ±100 % moves the curve across the whole input at any drive, and the DC blocker runs only while the instance's DC Filter is on (TODO 2026-10-18).

Pre Filter and Post Filter take their two cuts out of the path, since the cuts' 20 Hz floor otherwise always trims a sub-heavy patch.

On 2026-12-06 the effect gained a 10 ms level envelope for the uneven modes' shift, a drive-dependent low pass after Tape's curve and a gain-bandwidth low pass before Distortion's, so Drive does more than raise the input.
