# HarmonicKernelsPortable.cpp

Source: [`src/Generate/Overtone/Kernels/HarmonicKernelsPortable.cpp`](src/Generate/Overtone/Kernels/HarmonicKernelsPortable.cpp)

## Why it exists

- Added 2026-12-05 for the universal macOS installer, whose arm64 half can run neither the SSE2 nor the AVX2 kernel.
- It is plain C++ that the compiler vectorizes for whatever CPU it targets, so no NEON intrinsics had to be written or maintained.

## Design

- `renderPortable` steps four harmonics side by side, so the compiler can fill a register and one multiply's latency hides behind another's, as the SSE2 kernel's two groups do.
- `renderModulatedPortable` uses the same five-term sine polynomial and the same fold into -1/4..1/4 as the SSE2 and AVX2 kernels, so all three agree to rounding.
- It is compiled on every platform, which lets the unit tests on the Windows machine hold it to the scalar reference.
