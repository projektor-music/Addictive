# HarmonicKernels

Source: [`HarmonicKernels.h`](src/Generate/Overtone/Kernels/HarmonicKernels.h), [`HarmonicKernels.cpp`](src/Generate/Overtone/Kernels/HarmonicKernels.cpp)

The work was done because the 8 oscillator slots after the demo will multiply the audio load by 8, before effects are added.

The kernel is chosen at runtime by `select()`, once, in `OvertoneEngine::prepareToPlay()`.

Requiring AVX2 was rejected because the plugin would crash on older CPUs.

Shipping SSE2 only was rejected because it gives about half the gain.

The header deliberately does not include `<JuceHeader.h>`, because the AVX2 file includes it and an inline function compiled under `/arch:AVX2` could be linked into every other file.

The algorithm is the same two-pole recurrence as before; only summation order and fused multiply-add rounding differ, so kernels agree to rounding rather than bit for bit.
