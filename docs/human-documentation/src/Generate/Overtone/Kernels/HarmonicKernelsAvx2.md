# HarmonicKernelsAvx2

Source: [`HarmonicKernelsAvx2.cpp`](src/Generate/Overtone/Kernels/HarmonicKernelsAvx2.cpp)

The AVX2+FMA kernel steps four harmonics per register and is the only file `CMakeLists.txt` compiles with `/arch:AVX2`.

It runs two independent groups of four per pass so one recurrence chain's FMA latency hides behind the other's.

It includes nothing but the kernel header and `<immintrin.h>`, so no shared inline function is ever emitted as AVX2 code.

## 2026-12-05: x64 only

- The whole file sits inside `#if HARMONIC_KERNELS_X64`, and on macOS its AVX2 flags are passed with `-Xarch_x86_64`, because the universal build compiles every file for arm64 as well.
