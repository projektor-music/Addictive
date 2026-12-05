# HarmonicKernelsSse2

Source: [`HarmonicKernelsSse2.cpp`](src/Generate/Overtone/Kernels/HarmonicKernelsSse2.cpp)

The SSE2 kernel steps two harmonics per register and is the fallback every x64 CPU can run.

It mirrors the AVX2 kernel's structure without fused multiply-add, and only `HarmonicKernelsTests` exercises it on an AVX2 machine.

## 2026-12-05: x64 only

- The whole file sits inside `#if HARMONIC_KERNELS_X64`, because an arm64 Mac in the universal build has no SSE2, and `HarmonicKernelsPortable.cpp` serves it instead.
