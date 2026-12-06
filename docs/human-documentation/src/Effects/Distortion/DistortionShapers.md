# DistortionShapers

## Related docs

- [`DistortionEffect`](docs/human-documentation/src/Effects/Distortion/DistortionEffect.md)
- [`DistortionVisualizerComponent`](docs/human-documentation/src/Effects/Distortion/DistortionVisualizerComponent.md)

## Role

The distortion's memoryless curves.

## Design reasoning

- Twelve modes in five families -- Analog (Tube, Tape, Diode), Pedal (Overdrive, Distortion, Fuzz), Clipping (Soft Clip, Hard Clip), Shaping (Asymmetric, Rectify) and Folding (Wavefold, Sine Fold) -- leaning dirtier than Phase Plant, with bitcrush left for a V2 effect (2026-10-16 grilling).
- Overdrive, Distortion and Fuzz are the three classic pedal categories, Overdrive in the Tube Screamer style (2026-10-16 grilling).
- Character is one per-mode secondary control rather than a separate knob per mode (2026-10-16 grilling).

## History & evolution

- Created 2026-10-17 by the effects set's Distortion plan.

## Reference

- `tube()`, `tapeStatic()`, `diode()`, `opAmp()`, `fuzzStatic()`, `softClip()`, `hardClip()`, `asymmetric()`, `rectify()`, `wavefold()`, `sineFold()`, `staticCurve()`.

## Source files

**Documents this file:**
- [`src/Effects/Distortion/DistortionShapers.h`](src/Effects/Distortion/DistortionShapers.h)
- [`src/Effects/Distortion/DistortionShapers.cpp`](src/Effects/Distortion/DistortionShapers.cpp)

On 2026-12-06 Tube and Asymmetric became uneven at Character 0, Hard Clip's Character was centred on a pure clip at 50 %, and levelShift() names how far each uneven mode is pulled down by its own level, because the developer heard most modes turn a sine into the same square at high Drive.
