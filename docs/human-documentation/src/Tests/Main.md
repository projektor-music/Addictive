# Main.cpp

## Related docs
- Module doc: [`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md) — the four systems and the shared agent-invokable pattern.
- The two runners it dispatches to: [`docs/human-documentation/src/Tests/ScreenshotTestRunner.md`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md), [`docs/human-documentation/src/Tests/NullTestRunner.md`](docs/human-documentation/src/Tests/NullTestRunner.md).
- [`docs/lessons.md`](docs/lessons.md) — the entries on the `Addictive_Tests` output path and the always-reconfigure build requirement.

## Role
The `Addictive_Tests.exe` entry point: parses a subcommand, runs the matching system, formats results for both a human and a script, and returns an exit code.

## Design reasoning

**One binary, subcommand-dispatched — `git`'s shape, not three executables.** All three JUCE-side systems
need the same headless bootstrapping (`ScopedJuceInitialiser_GUI`, linking against the `Addictive` core), so
separate binaries would add CMake targets without buying isolation. `unittest`, `screenshot`, and `nulltest`
are therefore branches in `main()`. pluginval stays outside entirely — it is a third-party tool validating
the shipped artifact.

**Deliberately usable two ways, with no second protocol.** A developer runs it directly at a terminal while
authoring or debugging a test; the Python wrappers run the same binary and capture the same stdout and exit
code. There is **no machine-readable output mode** — and that is the point. A single output path means the
wrapper sees exactly what a human sees, and the tool gets exercised through ordinary direct use rather than
only through automation.

**`CapturingUnitTestRunner` exists because JUCE's default logging is console-only.** `juce::UnitTestRunner`
writes through the Logger; overriding `logMessage()` to append into a `juce::String` instead gives the
wrapper scripts clean structured text — test name, pass/fail, failure message — which is what the
agent-integration layer needs to hand to Claude for triage. The whole buffer is printed at the end.

**`setAssertOnFailure(false)` is required, not stylistic.** A failing assertion must produce a *reported
failure*, not a debugger break — otherwise a Debug-build run under a debugger halts on the first failure and
the remaining tests never run, which defeats a batch runner.

**Exit code is the contract: 0 for clean, 1 for anything else.** This is what lets the wrappers implement
the "don't call Claude on a clean pass" rule with a single check, and it is why `NEW` counts as a failure
alongside `FAIL` — an unreviewed first capture is not a pass.

**Every non-passing line carries its own reproduce command.** Both regression subcommands append
`reproduce: Addictive_Tests … --details` scoped to the single failing key or index. The narrowest possible
re-run is copy-pasteable from the failure itself rather than reconstructed from documentation — which
matters most for the agent path, where the triaging model has the output but not the surrounding context.

**The screenshot reproduce hint is qualified, and that is a correctness fix rather than formatting
(2026-08-20).** It prints `--key ComponentType::keyName`, because a bare key name is only unambiguous while
nothing else shares it — and pasting an ambiguous one used to act on whichever entry came first. The same
change made a failed `--key`/`--approve` print the runner's own reason (unknown name, ambiguous name, or a
suite that failed its uniqueness validation) instead of the flat `No such key`. **A refusal now explains
itself**, which is the difference between a developer fixing the name and a developer assuming the harness
is broken.

**Detail artifacts are opt-in via `--details`.** A normal run prints verdicts and numbers; `--details`
additionally writes new-render files and computes the expensive extra diagnostics (diff overlays, worst
windows). Cheap by default, thorough on demand — and the reproduce hints always include `--details`, so
escalating is one paste.

**Argument parsing is deliberately primitive.** `indexOf` on a `StringArray` plus a bounds check, no parsing
library. Every subcommand takes at most two options, and the surface is stable; a real parser would be more
code to maintain than it removes.

**`--approve` short-circuits before any test run.** Approval is a distinct operation from testing — it
re-renders one entry and overwrites its baseline — so it returns immediately rather than running a suite
whose results would be discarded.

## History & evolution

**Created 2026-07-05** with the unit-test system (`a825db4`, "Add JUCE UnitTest system and wire up
`Addictive_Tests`' `unittest` subcommand"), then extended as each runner landed. The one-binary decision was
settled in the design session before any of it was written, not discovered afterwards.

**The CLI shipped narrower than designed, in two places** — both deferrals with stated causes rather than
omissions:
- **`screenshot --state idle|hover|select`** was specified and only `idle` exists. Components have no
  test-only setters for `hovering`/`pressed` because config and component implementation stay separated by
  design, so driving those states needs the console/command system. See [`docs/human-documentation/src/Tests/ScreenshotTestRunner.md`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md).
- **`nulltest --all`** (the preset × settings matrix) was specified and never built — its defaults and
  baseline-naming scheme were never pinned down. See [`docs/human-documentation/src/Tests/NullTestRunner.md`](docs/human-documentation/src/Tests/NullTestRunner.md).

`printUsage()` reflects what exists, not what was planned, so the two gaps are invisible from the CLI itself.

**`--write-default-preset` was added as a fixture-authoring escape hatch**, not as part of the test surface.
It constructs a processor at default parameters and writes its state as plain-text XML, giving a
starting-point preset a developer can hand-edit — the bootstrap problem every fixture-based system has on
day one.

**Two build-system lessons shaped how this binary is invoked, and both live outside this file.** The
executable lands at `tests/bin/<Config>/Addictive_Tests.exe`, not the flat path originally assumed, because
a multi-config generator appends `/$<CONFIG>/` to `RUNTIME_OUTPUT_DIRECTORY` — so wrappers search both.
And [`build_debug_tests.py`](docs/human-documentation/scripts/build_debug_tests.md) **always reconfigures**, because a targeted build against a Visual Studio
generator invokes the `.vcxproj` directly, bypassing the `.sln`'s `ZERO_CHECK` edge, and therefore silently
misses new files added under `file(GLOB_RECURSE … CONFIGURE_DEPENDS)` — which showed up as an unresolved
external rather than a missing file.

## Open questions / friction with Plugin-vision

- **No `--help`.** An unrecognised subcommand prints usage and returns 1; there is no explicit help flag,
  which is the first thing anyone types.
- **Results formatting is duplicated per subcommand.** `runScreenshotTests()` and `runNullTests()` each
  hand-build their verdict lines with the same PASS/FAIL/NEW-plus-reproduce shape. A third regression system
  would copy it a third time.
- **The unit-test path has no `--details` equivalent**, so it is the one subcommand whose output granularity
  cannot be escalated.
- **Test selection is by name only.** `--filter` matches a `UnitTest` name; there is no way to run by
  category (the second `UnitTest` constructor argument, e.g. `"Core"`), which the files already populate.

## Reference

All functions are in an anonymous namespace except `main`.

- `class CapturingUnitTestRunner : juce::UnitTestRunner` — overrides `logMessage()` to append into a public
  `juce::String log` instead of writing to the Logger.
- `int runUnitTests(const juce::StringArray&)` — constructs the capturing runner, disables assert-on-failure,
  runs all tests or those matching `--filter`, prints the buffered log, sums failures across all results, and
  returns 0/1.
- `int runScreenshotTests(const juce::StringArray&)` — handles `--approve <name>` first and returns; otherwise
  reads `--key` and `--details`, runs the suite, prints a PASS/FAIL/NEW line per entry with percent-differing,
  any written artifact paths, and a reproduce hint for non-passes. `NEW` counts as a failure.
- `int runNullTests(const juce::StringArray&)` — handles `--write-default-preset <path>` and `--approve <n>`
  first; otherwise resolves the test-case JSON relative to the working directory, reads `--index`/`--details`,
  runs, and prints per-case verdicts with RMS diff, worst-window peaks, artifact paths, and a reproduce hint.
  A case that failed to load or render prints its `error` and counts as a failure.
- `void printUsage()` — the six supported invocations (one `unittest`, two `screenshot`, three `nulltest`).
- `int main(int, char*[])` — creates `juce::ScopedJuceInitialiser_GUI` (needed for a graphics context to exist
  headlessly at all), collects `argv` into a `StringArray`, and dispatches on `args[0]`; unknown or empty
  prints usage and returns 1.

## Source files

**Documents this file:**
- [`src/Tests/Main.cpp`](src/Tests/Main.cpp)

**Related — source for files this doc refers to:**
- [`scripts/build_debug_tests.py`](scripts/build_debug_tests.py)

A fourth subcommand, `bench`, was added on 2026-10-06 for the Release CPU benchmark (see `BenchmarkRunner`).
