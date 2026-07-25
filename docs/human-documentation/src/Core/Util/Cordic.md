# Cordic

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The implementation that superseded it: [`docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md).
- Its only remaining consumer: `src/Tests/UnitTests/CordicTests.cpp`.

## Role
A fixed-point-style rotation algorithm computing sine and cosine without a trig call — **dead code**, retained only by its own unit test, and scheduled for removal.

## Design reasoning

> **Read this file as history, not as architecture.** Nothing in the audio path uses it. It is documented because deleting it removes the last in-repo evidence of a real step in the generator's design, and that step is worth keeping once the code is gone.

**Why CORDIC was tried at all.** The first generator evaluated `std::sin` per harmonic per sample — roughly **10 million calls per second** for a single 100 Hz note at 512 partials. CORDIC replaces that with shifts and adds: 16 iterations of rotate-by-a-precomputed-angle, each step choosing direction by the sign of the remaining angle. The 2025 design work also wanted it **isolated in its own file** specifically so that "[`OvertoneEngine`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md) never cares *how* sine is computed" — which is exactly why it survives as a standalone namespace with no engine coupling, and why removing it is clean.

**The structure follows the algorithm.** `reduceAngleForCordic()` folds an arbitrary angle into the first quadrant plus a sign, because the core rotation only converges over a limited domain; `core_cordic()` runs the 16 rotations starting from the precomputed gain constant `0.607252935f` (the product of the per-iteration scaling factors, applied upfront so the result needs no final normalization); `sin()`/`cos()` pick the imaginary or real component and re-apply the sign.

**Why it lost.** It worked, and it was faster — but only enough to take CPU usage from roughly **400% to 300%**. That is a real improvement and still nowhere near viable, so the search continued. The eventual winner was the **recurrence relation** now in [`OvertoneEngine`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md), which computes one `cos()` and two `sin()` per harmonic **at note-on only** and derives every later sample from the previous two — reducing per-sample work to a multiply and a subtract, a different order of magnitude rather than a constant-factor win.

## History & evolution

**Born in the old repository** at `8c99041` (2025-12-21, "implemented Cordic algorithm for sine wave generation & started OvertoneEngine") and completed at `5c1d917` (2025-12-27, "Implemented full Cordic algorithm for harmonic generation"). It was in `Source/Util/`, and moved to `Core/Util/` at the CMake migration (`d01275f`).

**It is the *intermediate* step in a four-implementation arc**, and its place in that arc is the reason it exists: `std::sin` per sample → **CORDIC** (2025-12) → the recurrence relation (2025-12-29) → Fourier/IFFT (2026-01, abandoned). The Fourier/IFFT route was rejected on two grounds — the mathematics was beyond what the developer was willing to build the core generator on without being able to reason about it, and **windowing**: the optimal block size depends on the frequency being generated, with no clean way to carry a partial window across a `processBlock()` boundary.

**⚠ That order was corrected 2026-07-26.** This doc previously placed Fourier/IFFT *third*, before the recurrence relation, and dismissed git's contrary ordering as an artifact of **data loss**. The ChatGPT export dates the FFT/IFFT threads to **2026-01-13 / 01-20 / 01-21** — there is no FFT conversation anywhere in December — and git's author dates match its commit dates exactly. **Fourier/IFFT came last**, after the recurrence relation was already working; the developer confirmed this over the recollection. CORDIC's own position is unchanged: it remains the intermediate step, and it remains the one that lost on *insufficient* gain rather than on comprehensibility.

**Data loss still explains the old repo's ending, just not its ordering.** That repo's `HEAD` sits on the abandoned FFT branch with `renderBlockIFFT()` still present and the recurrence fields stripped from `ActiveNote`. Work moved between a laptop and a desktop, the recurrence implementation did not survive intact, and it was recovered from the ChatGPT threads and reimplemented cleanly once this repository began. **Git recorded the wreckage of the ending — not a scrambled order.**

**It has been dead since that reimplementation.** `OvertoneEngine` has never called it in this repository.

**A live artifact worth preserving in the record:** the header's own comment on `angleTable` — *"was also constexpr but that causes compile errors, see if there is a way to keep that maybe or if it is ok like this"* — because `std::atan` is not `constexpr`. It is an unresolved note from the original author, left in place.

## Open questions / friction with Plugin-vision

- **Scheduled for removal.** The developer intends to delete it for the demo release or the open-source cut — removing the last trace of the abandoned intermediate implementation. **The history above should be considered the thing being preserved**, since deletion removes the code that currently evidences it.
- **`cos()` is wrong in two quadrants, and has been all along.** `reduceAngleForCordic()` returns a single `sign` that is correct for **sine** (positive in quadrants I and II, negative in III and IV). Cosine has a different sign pattern — positive in I and **IV**, negative in II and III — so `cos()` returns the wrong sign for angles in quadrants II and IV. The bug has survived because **nothing consumes it** — the audio path never used `cos()`.
  - **⚠ Corrected 2026-07-26: `CordicTests` does catch this, and therefore should be failing today.** An earlier version of this entry implied the test passed. It does not: the suite sweeps `[0, 2π)` in 32 steps at a `0.001` tolerance, so it lands squarely in the broken quadrants (at `2π·9/32 ≈ 1.767 rad`, `Cordic::cos()` returns `+0.195` against `std::cos`'s `−0.195`). What is actually true is that **nothing runs it** — there is no `run_unit_tests.py` wrapper, so `Addictive_Tests.exe unittest` has to be invoked by hand. **Unverified by execution**: this is derived from reading the reduction logic and the test's angle sweep, not from a run.
  - The lesson survives the correction and gets sharper: dead code did not merely go untested, it went **visibly red without anyone seeing the red**. The liability is the unrun suite as much as the leftover code.
- **`angleTable` is a mutable global.** It is `inline` and non-`const` (forced by the `constexpr` problem above), so it is writable by anything that includes the header. Irrelevant given the removal plan, but it would be a real hazard if the code were ever revived.

## Reference

All members are namespace-scope entities in `namespace Cordic`.

- `constexpr int iterations = 16` — rotation count, setting the precision.
- `std::array<float, iterations> angleTable` — precomputed `atan(2^-i)` rotation angles. `inline`, **not** `constexpr` (see the in-code comment).
- `struct ReducedAngle { float theta; float sign; }` — a first-quadrant angle plus the sign to re-apply.
- `constexpr float gain = 0.607252935f` — the cumulative scaling factor, applied as the starting `x` so no final normalization is needed.
- `float sin(float angle)` — reduces, runs the core, returns `sign * y`.
- `float cos(float angle)` — reduces, runs the core, returns `sign * x`. **Incorrect in quadrants II and IV** (see Open questions).
- `ReducedAngle reduceAngleForCordic(float phi)` — quadrant fold; sign is `+1` for quadrants I/II and `−1` for III/IV, which is the sine convention.
- `std::pair<float, float> core_cordic(float domainAngle)` — the 16-iteration rotation loop; returns `{x, y}` ≈ `{cos, sin}` of the reduced angle.

## Source files

**Documents this file:**
- [`src/Core/Util/Cordic.h`](src/Core/Util/Cordic.h)
- [`src/Core/Util/Cordic.cpp`](src/Core/Util/Cordic.cpp)

**Related — source for files this doc refers to:**
- [`src/Generators/OvertoneGenerator/OvertoneEngine.h`](src/Generators/OvertoneGenerator/OvertoneEngine.h)
- [`src/Generators/OvertoneGenerator/OvertoneEngine.cpp`](src/Generators/OvertoneGenerator/OvertoneEngine.cpp)
