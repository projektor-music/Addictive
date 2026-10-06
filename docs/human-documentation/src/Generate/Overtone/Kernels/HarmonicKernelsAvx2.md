# HarmonicKernelsAvx2

Source: [`HarmonicKernelsAvx2.cpp`](src/Generate/Overtone/Kernels/HarmonicKernelsAvx2.cpp)

The AVX2+FMA kernel steps four harmonics per register and is the only file `CMakeLists.txt` compiles with `/arch:AVX2`.

It runs two independent groups of four per pass so one recurrence chain's FMA latency hides behind the other's.

It includes nothing but the kernel header and `<immintrin.h>`, so no shared inline function is ever emitted as AVX2 code.
