# Cordic

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The implementation that superseded it: [`docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md).

## Role
A fixed-point-style rotation algorithm computing sine and cosine without a trig call — **removed from the codebase at `2276614` (2026-08-08)**. This doc is the surviving record of it.

## Design reasoning

> **Read this file as history, not as architecture. The code it describes no longer exists.** Nothing in the audio path ever used it here. It is documented because deleting it removed the last in-repo evidence of a real step in the generator's design, and that step is worth keeping now that the code is gone — that was the stated precondition for allowing the deletion at all.

**Why CORDIC was tried at all.** The first generator evaluated `std::sin` per harmonic per sample — roughly **10 million calls per second** for a single 100 Hz note at 512 partials. CORDIC replaces that with shifts and adds: 16 iterations of rotate-by-a-precomputed-angle, each step choosing direction by the sign of the remaining angle. The 2025 design work also wanted it **isolated in its own file** specifically so that "[`OvertoneEngine`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md) never cares *how* sine is computed" — which is exactly why it survives as a standalone namespace with no engine coupling, and why removing it is clean.

**The structure follows the algorithm.** `reduceAngleForCordic()` folds an arbitrary angle into the first quadrant plus a sign, because the core rotation only converges over a limited domain; `core_cordic()` runs the 16 rotations starting from the precomputed gain constant `0.607252935f` (the product of the per-iteration scaling factors, applied upfront so the result needs no final normalization); `sin()`/`cos()` pick the imaginary or real component and re-apply the sign.

**Why it lost.** It worked, and it was faster — but only enough to take CPU usage from roughly **400% to 300%**. That is a real improvement and still nowhere near viable, so the search continued. The eventual winner was the **recurrence relation** now in [`OvertoneEngine`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md), which computes one `cos()` and two `sin()` per harmonic **at note-on only** and derives every later sample from the previous two — reducing per-sample work to a multiply and a subtract, a different order of magnitude rather than a constant-factor win.

## History & evolution

**Born in the old repository** at `8c99041` (2025-12-21, "implemented Cordic algorithm for sine wave generation & started OvertoneEngine") and completed at `5c1d917` (2025-12-27, "Implemented full Cordic algorithm for harmonic generation"). It was in `Source/Util/`, and moved to `Core/Util/` at the CMake migration (`d01275f`).

**It is the *intermediate* step in a four-implementation arc**, and its place in that arc is the reason it exists:

`std::sin` per sample → **CORDIC** (2025-12) → the recurrence relation (2025-12-29) → Fourier/IFFT (2026-01, abandoned)

CORDIC lost on *insufficient* gain rather than on comprehensibility, which is what separates it from the last step: the Fourier/IFFT route was rejected because the mathematics was beyond what the developer was willing to build the core generator on without being able to reason about it, and because of **windowing** — the optimal block size depends on the frequency being generated, with no clean way to carry a partial window across a `processBlock()` boundary. The full arc, with dates and sources, is in [`docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md).

**It has been dead since the move to this repository.** The old repo's `HEAD` sits on the abandoned FFT branch with `renderBlockIFFT()` still present and the recurrence fields stripped from `ActiveNote`; work had moved between a laptop and a desktop and the recurrence implementation did not survive intact, so it was recovered from the ChatGPT threads and reimplemented cleanly when this repository began. `Cordic` came across with that migration but `OvertoneEngine` has never called it here.

**An artifact preserved here rather than in the code.** `angleTable` used to carry the developer's own unresolved note — *"was also constexpr but that causes compile errors, see if there is a way to keep that maybe or if it is ok like this"* — the cause being that `std::atan` is not `constexpr`. The 2026-07-26 comment pass replaced it with a stated contract (a mutable global, non-`const` because it cannot be `constexpr`, harmless only because the file was going away). Both the note and the contract that replaced it went with the file at `2276614`, so **this doc is the only place either wording survives** — which is the point of recording it: the uncertainty was real and predates the answer.

## Open questions / friction with Plugin-vision

- ~~**Scheduled for removal.**~~ **Done at `2276614`, 2026-08-08**, ahead of the demo/open-source cut the developer had originally pencilled it in for. What moved the date was a second argument that only appeared later: `CordicTests` was **red**, so this was not inert dead code but dead code that broke the unit suite, and deleting it was the cheapest of the three available fixes (the others being fixing `cos()` or deleting only the test). **The history above is the thing that was preserved**, and preserving it first was the condition on deleting at all.
- ~~**`cos()` is wrong in two quadrants, and has been all along.**~~ **Confirmed by execution, then deleted with the code.** `reduceAngleForCordic()` returned a single `sign` correct for **sine** (positive in quadrants I and II, negative in III and IV). Cosine has a different pattern — positive in I and **IV**, negative in II and III — so `cos()` returned the wrong sign in quadrants II and IV. It survived because **nothing in the audio path ever consumed `cos()`**.
  - **The prediction was made by reading the code, and the run matched it exactly.** This doc previously stated the suite "should be failing today," derived from the reduction logic against the test's angle sweep rather than from executing anything, and named `2π·9/32 ≈ 1.767 rad` as a failing point where `Cordic::cos()` returns `+0.195` against `std::cos`'s `−0.195`. When the suite was finally run (2026-07-26, and again 2026-08-08) it failed **14 of 64**, and test 20 reported that exact angle and those exact values. Worth recording as a case where static reasoning about numerical code held up.
  - **The liability was the unrun suite as much as the leftover code.** Dead code did not merely go untested; it went visibly red with nobody positioned to see the red — unit tests are still the one testing system with no wrapper script (no `run_unit_tests.py`; `Addictive_Tests.exe unittest` is invoked by hand). **With this suite gone the unit run is fully green**, which means the next red is meaningful rather than lost in known noise.
- **`angleTable` was a mutable global.** `inline` and non-`const` (forced by the `constexpr` problem above), so writable by anything including the header. Moot now, but it would be a real hazard if the algorithm were ever revived from this doc.

## Reference

**Historical.** These entities no longer exist; the list is kept so the algorithm's shape is recoverable from this doc alone. All were namespace-scope in `namespace Cordic`.

- `constexpr int iterations = 16` — rotation count, setting the precision.
- `std::array<float, iterations> angleTable` — precomputed `atan(2^-i)` rotation angles. `inline`, **not** `constexpr`, because `std::atan` is not `constexpr`.
- `struct ReducedAngle { float theta; float sign; }` — a first-quadrant angle plus the sign to re-apply.
- `constexpr float gain = 0.607252935f` — the cumulative scaling factor, applied as the starting `x` so no final normalization is needed.
- `float sin(float angle)` — reduces, runs the core, returns `sign * y`.
- `float cos(float angle)` — reduces, runs the core, returns `sign * x`. **Incorrect in quadrants II and IV** (see Open questions).
- `ReducedAngle reduceAngleForCordic(float phi)` — quadrant fold; sign is `+1` for quadrants I/II and `−1` for III/IV, which is the sine convention.
- `std::pair<float, float> core_cordic(float domainAngle)` — the 16-iteration rotation loop; returns `{x, y}` ≈ `{cos, sin}` of the reduced angle.

## Source files

**Documents this file: none — the source is gone.** `src/Core/Util/Cordic.h`, `src/Core/Util/Cordic.cpp` and `src/Tests/UnitTests/CordicTests.cpp` were deleted together at **`2276614`** (2026-08-08); the test was the header's only consumer anywhere in `src/`, so nothing needed an include change and no CMake edit was required (source discovery is `file(GLOB_RECURSE ...)`). Read them at `2276614^` if the implementation itself is ever wanted.

**This is the one doc in the tree with no live source behind it**, and deliberately so — it is the mirror's designated exception, not a stale entry. A link check will find no `src/` target here; that is the expected result.

**Related — source for files this doc refers to:**
- [`src/Generators/OvertoneGenerator/OvertoneEngine.h`](src/Generators/OvertoneGenerator/OvertoneEngine.h)
- [`src/Generators/OvertoneGenerator/OvertoneEngine.cpp`](src/Generators/OvertoneGenerator/OvertoneEngine.cpp)
