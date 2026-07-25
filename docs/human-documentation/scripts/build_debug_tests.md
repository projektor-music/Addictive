# build_debug_tests.py

## Related docs
- Module doc: [`docs/human-documentation/scripts/_module.md`](docs/human-documentation/scripts/_module.md).
- Its importers: `run_screenshot_tests.py`, `run_null_tests.py` (and a planned `run_unit_tests.py`).
- What it builds: [`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md), [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md).
- [`docs/lessons.md`](docs/lessons.md) — the 2026-07-05 build-system entries this file is the direct product of.

## Role
Shared helper — never run directly — that builds `Addictive_Tests` in Debug and returns the path to the resulting executable.

## Design reasoning

**It exists because three wrappers need the same two non-obvious things.** All the JUCE-side test wrappers
build and run the *same* binary with a different subcommand, so both the build and the exe-location logic
would otherwise be copied three times — and both are subtler than they look.

**It always reconfigures, and that is the single most important decision in the file.** With the Visual
Studio generator, `cmake --build <dir> --target Addictive_Tests` invokes that target's `.vcxproj`
**directly**, bypassing the `.sln` and therefore the `ZERO_CHECK` dependency edge. `ZERO_CHECK` is what
would otherwise notice that `file(GLOB_RECURSE … CONFIGURE_DEPENDS)` picked up a newly added `.cpp`/`.h` and
re-run CMake. Skip it, and a stale project file silently keeps building the old source list.

> **The failure mode is what makes this worth a paragraph rather than a line: it surfaces as an unresolved
> external symbol, not as a missing file.** Confirmed the hard way — [`NullTestRunner.cpp`](docs/human-documentation/src/Tests/NullTestRunner.md)/`.h` were added
> under `src/Tests/` and simply never linked in, because an earlier "skip configure if `CMakeCache.txt`
> exists" optimization meant no reconfigure ever ran. The chosen fix is deliberately blunt: **reconfigure
> every run** rather than trying to detect when a reconfigure is needed. A few seconds per run against a
> class of confusing linker errors.

**It locates the exe by checking two paths, not by assuming one.** Where `Addictive_Tests.exe` lands depends
on the generator: single-config generators (Ninja) honour `RUNTIME_OUTPUT_DIRECTORY` flatly, while
**multi-config generators (Visual Studio — which is what both of this project's build dirs actually use)
append a `/<Config>/` subfolder automatically.** So the file checks `tests/bin/Addictive_Tests.exe` first,
then `tests/bin/Debug/Addictive_Tests.exe`, and fails with a clear message if neither exists. The testing
plan had assumed the flat path.

**It uses its own dedicated build directory** (`Addictive_Tests Debug/`) rather than reusing CLion's
`cmake-build-debug`. The reason is concrete: that directory's nested `juceaide` sub-build was cached with a
different generator than the outer project on this machine, so a plain reconfigure fails outright with
*"generator … does not match the generator used previously."* A dedicated, freshly-configured directory
avoids the entanglement rather than trying to repair it. This mirrors `build_release_vst3.py`'s own separate
output directory.

**CMake discovery falls back to CLion's bundle**, same as the other scripts — `shutil.which('cmake')` first,
then a recursive glob under `C:\Program Files\JetBrains\`, then a clear exit message.

**It exits the process on failure rather than raising.** Every caller is a thin script whose only sensible
response to a failed build is to stop, so `sys.exit` with a message keeps the wrappers free of error
handling they would all implement identically.

## History & evolution

**Created 2026-07-05** (`51ebb70`, "Add audio rendering regression harness (§5), completing the
testing-system plan") — extracted at the moment a *second* wrapper needed the same build logic, not
speculatively upfront.

**Both of its distinctive behaviours are corrections, not original design**, and both were learned by being
bitten:
- The **always-reconfigure** rule replaced an explicit "skip configure if `CMakeCache.txt` exists"
  optimization that had seemed obviously correct.
- The **two-path exe lookup** replaced the flat `tests/bin/Addictive_Tests.exe` the testing-system plan's §10
  had specified, once the multi-config generator's `/<Config>/` behaviour was understood.

Both were recorded in `docs/lessons.md` on 2026-07-05, and the same investigation established a fact
`CLAUDE.md` now carries: **both existing build dirs use the Visual Studio generator, not Ninja**, confirmed
from each dir's `CMakeCache.txt`. That has a second consequence documented in
[`docs/human-documentation/scripts/check_warnings.md`](docs/human-documentation/scripts/check_warnings.md) — no `compile_commands.json` is ever produced there.

**The docstring anticipates a third importer** — "(later) `run_unit_tests.py`" — which still does not exist.

## Open questions / friction with Plugin-vision

- **The generator is hardcoded** as `Visual Studio 17 2022` in the configure call. Correct for this machine,
  but it makes the script non-portable in a way the *discovery* logic elsewhere in the folder deliberately
  is not.
- **Always-reconfiguring is a blunt fix with a real cost** that grows with project size. It is the right
  trade today; it is worth revisiting if configure time becomes noticeable, ideally by fixing the
  `ZERO_CHECK` bypass rather than by reinstating a detection heuristic.
- **Debug only.** There is no way to build the test binary in Release, so nothing exercises the tests against
  the optimized build — which is where a floating-point or timing difference in the null tests would most
  plausibly appear.
- **Nothing outstanding on the ignore rules.** `/Addictive_Tests Debug/` is listed in `.gitignore`
  alongside `cmake-build*/`, `VST Build/` and `/VST3 Release/`, and the binary's output path `tests/bin/`
  has its own entry.

## Reference

Module-level:
- `PROJECT_ROOT` — the repository root, derived from the script's own location.
- `BUILD_DIR` — `Addictive_Tests Debug/`, a dedicated directory (see Design reasoning).

Functions:
- `find_cmake() -> str` — `PATH` first, then a recursive glob of CLion's bundled cmake, then `sys.exit`.
- `find_test_exe() -> Path` — checks `tests/bin/Addictive_Tests.exe`, then `tests/bin/Debug/Addictive_Tests.exe`;
  exits with a message naming both if neither is present.
- `build() -> Path` — configures (always) with the Visual Studio 17 2022 generator, builds the
  `Addictive_Tests` target in Debug, exits on either failure, and returns `find_test_exe()`.

## Source files

**Documents this file:**
- [`scripts/build_debug_tests.py`](scripts/build_debug_tests.py)

**Related — source for files this doc refers to:**
- [`src/Tests/NullTestRunner.h`](src/Tests/NullTestRunner.h)
- [`src/Tests/NullTestRunner.cpp`](src/Tests/NullTestRunner.cpp)
