# Engine 2 — SIMD harmonic kernels

> **FINISHED 2026-10-06, and with it the engine-optimisation set**; no plan of the set is active.

Vectorises the harmonic recurrence across harmonics, with an AVX2+FMA kernel and an SSE2 fallback chosen at runtime, for the 10–20× the 8 oscillator slots will need.

Plan 2 of 2 in the engine-optimisation set.

## Status

- **Last completed:** chapter 4.
- **Next:** nothing; plan and set finished.
- **Null tests after the kernel:** overtone #0–#6 PASS 0.000000; aliasing #0 FAIL 0.552892 as before; modulation #1 and #3 PASS 0.000000, #0 and #2 NEW as before.
- **Unit tests:** all pass except `UserSettingsManager`'s standalone-default check, which reads this machine's saved settings and failed before this set too; no engine test needed a tolerance.
- **Benchmark, kernel AVX2+FMA (CPU / worst block):** #0 0.27% / 0.42%; #1 1.25% / 1.91%; #2 5.86% / 9.41%; #3 0.35% / 1.18%; #4 6.12% / 11.91%; recorded as the new baseline.
- **Drift:** none; validated against the code on 2026-10-06, assuming plan 1's declarations.

## Settled decisions

- Runtime dispatch, chosen over requiring AVX2 (which crashes older CPUs) and over SSE2 only (about half the gain).
- The unit-test cap rises from 53 to 54 for `HarmonicKernelsTests`, the only thing that runs the SSE2 kernel on an AVX2 machine.
- The algorithm is unchanged; only summation order and fused multiply-add rounding move the output, by far less than the null-test threshold, so no baseline is re-approved.

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/Overtone/Kernels/HarmonicKernels.h` | New: the kernel interface. |
| `src/Generate/Overtone/Kernels/HarmonicKernels.cpp` | New: `select()`. |
| `src/Generate/Overtone/Kernels/HarmonicKernelsSse2.cpp` | New: the SSE2 kernel. |
| `src/Generate/Overtone/Kernels/HarmonicKernelsAvx2.cpp` | New: the AVX2+FMA kernel, compiled with `/arch:AVX2`. |
| `CMakeLists.txt` | Per-file `/arch:AVX2` on the AVX2 kernel. |
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | Holds the selected kernel; `renderVoiceHarmonics()` calls it. |
| `src/Tests/UnitTests/HarmonicKernelsTests.cpp` | New: both kernels against a scalar reference. |
| `src/Tests/Main.cpp` | The bench header line names the kernel. |
| `docs/conventions.md`, `docs/structure.md`, `docs/glossary.md` | See chapter 4. |
| `docs/human-documentation/src/Generate/Overtone/Kernels/` | Three new docs. |

---

## Chapter 1 — Kernel interface and test

This chapter fixes the kernel contract and writes the test before any kernel exists.

Testable under rule 1 (DSP math with an implementation-independent answer).

### Declaration — `src/Generate/Overtone/Kernels/HarmonicKernels.h`

```cpp
#pragma once

// Deliberately without <JuceHeader.h>: HarmonicKernelsAvx2.cpp includes this under /arch:AVX2, and
// any inline function pulled in there could be emitted as AVX2 code the linker then hands to every
// other file, crashing CPUs without AVX2.

namespace HarmonicKernels
{
    /** The longest segment a kernel accepts, which sizes its accumulator on the stack. */
    inline constexpr int maxSamples = 32;

    /**
        Steps `harmonicCount` two-pole recurrences `numSamples` times and overwrites output[s] with
        the volume-weighted sum of every harmonic at step s.

        Per harmonic h and step: y = coefficients[h] * lastSamples[h] - secondLastSamples[h], then
        secondLastSamples[h] = lastSamples[h] and lastSamples[h] = y, contributing y * volumes[h].
        Summation order is unspecified, so two kernels agree to rounding, not bit for bit.

        `numSamples` is 0..maxSamples and `harmonicCount` is non-negative; harmonics at or above
        `harmonicCount` are neither read nor written. No pointer needs any alignment. Real-time
        safe: no allocation, no locks.
    */
    using Function = void (*)(const double* coefficients,
                              double* lastSamples,
                              double* secondLastSamples,
                              const float* volumes,
                              int harmonicCount,
                              double* output,
                              int numSamples) noexcept;

    /** Two harmonics per register. Runs on every x64 CPU. */
    void renderSse2(const double* coefficients, double* lastSamples, double* secondLastSamples,
                    const float* volumes, int harmonicCount, double* output, int numSamples) noexcept;

    /** Four harmonics per register, with fused multiply-add. Calling it on a CPU without AVX2 and FMA3 crashes. */
    void renderAvx2Fma(const double* coefficients, double* lastSamples, double* secondLastSamples,
                       const float* volumes, int harmonicCount, double* output, int numSamples) noexcept;

    /** A kernel and its display name. */
    struct Selection
    {
        Function render = nullptr;
        const char* name = "";
    };

    /** renderAvx2Fma ("AVX2+FMA") when the CPU has both AVX2 and FMA3, otherwise renderSse2 ("SSE2"). */
    Selection select() noexcept;
}
```

### Test — `src/Tests/UnitTests/HarmonicKernelsTests.cpp`

`class HarmonicKernelsTests : public juce::UnitTest`, constructed as `juce::UnitTest("Harmonic kernels", "Generate")`, registered as `static HarmonicKernelsTests harmonicKernelsTests;`.

- A local `reference()` is the plain sample-outer, harmonic-inner double loop from plan 1's `renderVoiceHarmonics()`, taking the same arguments as `Function`.
- A local `makeState(juce::Random&, int count)` fills 512-wide `std::array`s: angle θ uniform in [0.01, 3.13], coefficient `2 cos θ`, phase φ uniform in [0, 2π), last `sin φ`, second-last `sin(φ − θ)`, volume uniform in [0, 1).
- The random seed is fixed at 20261006, so a failure reproduces.
- For each kernel under test, for every `harmonicCount` in {0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 100, 511, 512} and `numSamples` in {0, 1, 5, 32}, it runs the kernel and the reference on copies of one state.
- Every output and every final last and second-last sample must be within 1e-9 of the reference.
- Every harmonic at or above `harmonicCount` must be left bit-identical, which is checked by filling those with a sentinel of 12345.0.
- An output slot at or beyond `numSamples` must be untouched, which is checked by filling output with a sentinel.
- `beginTest("SSE2 matches the scalar reference")` always runs.
- `beginTest("AVX2+FMA matches the scalar reference")` runs only when `juce::SystemStats::hasAVX2() && juce::SystemStats::hasFMA3()`, and otherwise calls `logMessage("AVX2+FMA not available on this CPU; skipped")`.
- `beginTest("select() picks AVX2+FMA exactly when the CPU has both")` compares `select().render` and `.name` against the two flags.

### Checkboxes

- [x] Write `HarmonicKernels.h` as declared above.
- [x] Write `HarmonicKernelsTests.cpp` as specified, including `"Generate/Overtone/Kernels/HarmonicKernels.h"`, `<array>` and `<cmath>`.
- [x] In `docs/conventions.md` → Testing rule 5, append "It was raised to 54 on 2026-10-06 for the engine's `HarmonicKernelsTests`."
- [x] Commit `test(engine): harmonic kernel contract and reference test`.

---

## Chapter 2 — The kernels and their dispatch

This chapter implements both kernels so the chapter-1 test passes.

### `HarmonicKernels.cpp`

Includes `<JuceHeader.h>` and `"Generate/Overtone/Kernels/HarmonicKernels.h"`; `select()` returns `{ renderAvx2Fma, "AVX2+FMA" }` when `juce::SystemStats::hasAVX2() && juce::SystemStats::hasFMA3()`, otherwise `{ renderSse2, "SSE2" }`.

### `HarmonicKernelsAvx2.cpp`

Includes only `"Generate/Overtone/Kernels/HarmonicKernels.h"` and `<immintrin.h>`. The algorithm:

```cpp
__m256d accumulators[maxSamples];
for (int s = 0; s < numSamples; ++s)
    accumulators[s] = _mm256_setzero_pd();

int h = 0;
for (; h + 8 <= harmonicCount; h += 8)
{
    // Load two groups of four: coefficients, last, second-last, and volumes widened with _mm256_cvtps_pd.
    for (int s = 0; s < numSamples; ++s)
    {
        const __m256d nextA = _mm256_fmsub_pd(coefficientA, lastA, secondLastA);
        const __m256d nextB = _mm256_fmsub_pd(coefficientB, lastB, secondLastB);
        secondLastA = lastA; lastA = nextA;
        secondLastB = lastB; lastB = nextB;
        accumulators[s] = _mm256_add_pd(accumulators[s],
                                        _mm256_fmadd_pd(nextA, volumeA, _mm256_mul_pd(nextB, volumeB)));
    }
    // Store both groups' last and second-last back.
}
```

- Two independent groups per pass hide the four-cycle FMA latency of each recurrence chain.
- One further group of four handles `harmonicCount − h ≥ 4`, using the same pattern with one register set.
- The remaining 0–3 harmonics run a plain scalar loop into a local `double tail[maxSamples]` zeroed for `numSamples`.
- Finally `output[s]` is the horizontal sum of `accumulators[s]` (`_mm256_castpd256_pd128`, `_mm256_extractf128_pd`, `_mm_add_pd`, `_mm_unpackhi_pd`, `_mm_add_sd`) plus `tail[s]`.
- Every load and store is unaligned (`_mm256_loadu_pd`, `_mm_loadu_ps`, `_mm256_storeu_pd`).

### `HarmonicKernelsSse2.cpp`

Includes `<JuceHeader.h>`, `"Generate/Overtone/Kernels/HarmonicKernels.h"` and `<emmintrin.h>`. It mirrors the AVX2 kernel with `__m128d`:
- the main pass takes two groups of two harmonics, using `_mm_sub_pd(_mm_mul_pd(c, last), secondLast)` for the step and `_mm_add_pd(_mm_mul_pd(nextA, volumeA), _mm_mul_pd(nextB, volumeB))` for the contribution;
- one further group of two, then a scalar tail of 0–1 harmonics;
- volumes are widened with `_mm_cvtps_pd` on two floats loaded through `_mm_castpd_ps(_mm_load_sd(...))`;
- the horizontal sum uses `_mm_unpackhi_pd` and `_mm_add_sd`.

### `CMakeLists.txt`

Directly after `target_sources(Addictive PRIVATE ...)`:

```cmake
# The one file allowed AVX2 instructions; HarmonicKernels::select() only calls it on a CPU that has them.
set(AVX2_KERNEL ${CMAKE_CURRENT_SOURCE_DIR}/src/Generate/Overtone/Kernels/HarmonicKernelsAvx2.cpp)
if (MSVC)
    set_source_files_properties(${AVX2_KERNEL} PROPERTIES COMPILE_OPTIONS "/arch:AVX2")
else()
    set_source_files_properties(${AVX2_KERNEL} PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma")
endif()
```

### Checkboxes

- [x] Write `HarmonicKernels.cpp`, `HarmonicKernelsAvx2.cpp` and `HarmonicKernelsSse2.cpp` as specified, each with the project file-header block.
- [x] Add the CMake block above.
- [x] Run `python scripts/run_unit_tests.py --filter "Harmonic kernels"`; all three tests must pass, and the AVX2 one must not be skipped on this machine.
- [x] Commit `perf(engine): SSE2 and AVX2+FMA harmonic kernels`.

---

## Chapter 3 — Wire the kernel into the engine

This chapter makes every voice render through the selected kernel and records the gain.

Not unit-testable beyond chapter 1: verified by the null tests and the benchmark.

### `OvertoneEngine` changes

- `OvertoneEngine.h` includes `"Generate/Overtone/Kernels/HarmonicKernels.h"`.
- Beside the scratch arrays, add a member with its comment: `// Chosen once in prepareToPlay() from the CPU's features; SSE2 until then, which every x64 CPU runs.` followed by `HarmonicKernels::Function harmonicKernel = HarmonicKernels::renderSse2;`.
- `prepareToPlay()` sets `harmonicKernel = HarmonicKernels::select().render;` before the voice pool is assigned.
- `renderVoiceHarmonics()`'s body becomes the one call `harmonicKernel(note.recurrenceCoefficients.data(), note.lastSample.data(), note.secondLastSample.data(), note.volumes.data(), note.activeHarmonicCount, output, numSamples);`.
- `OvertoneEngine.cpp` adds `static_assert(Constants::modulationChunkSamples <= HarmonicKernels::maxSamples);` at file scope.
- The `renderVoiceHarmonics()` header comment adds that summation order follows the selected kernel, so output agrees across CPUs to rounding, not bit for bit.
- The class comment's per-sample-cost paragraph keeps its claim and adds that the recurrence runs across harmonics in SIMD registers.

### `src/Tests/Main.cpp`

`runBenchmark()`'s first line becomes `Benchmark: <n> repetitions, <cpu>, kernel <HarmonicKernels::select().name>`.

### Checkboxes

- [x] Make the `OvertoneEngine` and `Main.cpp` changes above.
- [x] Run the three null-test files; every case that passed before must still PASS (below RMS 0.0001), and each RMS goes into Status. If a case fails, the kernel is wrong and gets fixed, never re-approved.
- [x] Run `python scripts/run_unit_tests.py`; if an engine test fails only on an exact float comparison that summation order moved, give it a 1e-9 tolerance and note the test in Status, and treat any other failure as a kernel bug.
- [x] Run `python scripts/run_benchmark.py --compare --record` and write the five figures and the kernel name into Status.
- [x] Commit `perf(engine): render harmonics through the selected SIMD kernel`, including the new `tests/audio/bench_baseline.json`.

---

## Chapter 4 — Documentation

This chapter records the kernel design where future sessions look for it.

Not testable: documentation.

### Checkboxes

- [x] Append to `docs/conventions.md` → "Build system / CMake": "**`HarmonicKernelsAvx2.cpp` and `HarmonicKernels.h` are the only files that do not include `<JuceHeader.h>` (settled 2026-10-06)** — an inline function compiled under `/arch:AVX2` can be linked into every other file and crash a CPU without AVX2."
- [x] Add the four kernel files and `HarmonicKernelsTests` to `docs/structure.md`, one line each.
- [x] Add to `docs/glossary.md`: "### Harmonic kernel" — "The function that steps a voice's harmonic recurrences over one segment; `HarmonicKernels::select()` picks the AVX2+FMA one or the SSE2 fallback once, in `prepareToPlay()`."
- [x] Write `docs/human-documentation/src/Generate/Overtone/Kernels/HarmonicKernels.md`, `HarmonicKernelsAvx2.md`, and `HarmonicKernelsSse2.md` (unit tests have no mirror docs); the first records runtime dispatch and the two rejected options (AVX2 required crashes older CPUs; SSE2 only halves the gain), and the reason the work was done (8 oscillator slots will multiply the load by 8).
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both must report zero findings.
- [x] Mark this plan and the set finished in Status, and commit `docs: harmonic kernels conventions, structure and glossary`.
