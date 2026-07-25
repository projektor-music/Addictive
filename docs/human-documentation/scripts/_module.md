# scripts — module doc

## Related docs
- [`docs/conventions.md`](docs/conventions.md) — project conventions these scripts enforce or scaffold.
- [`docs/lessons.md`](docs/lessons.md) — several entries here exist *because* of a script; the build-system ones are load-bearing for [`docs/human-documentation/scripts/build_debug_tests.md`](docs/human-documentation/scripts/build_debug_tests.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §14 "Command System" — the in-plugin counterpart to some of this tooling.
- The C++ side of the testing systems: [`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md).
- Per-file docs: [`docs/human-documentation/scripts/new_file.md`](docs/human-documentation/scripts/new_file.md), [`docs/human-documentation/scripts/check_warnings.md`](docs/human-documentation/scripts/check_warnings.md), [`docs/human-documentation/scripts/build_debug_tests.md`](docs/human-documentation/scripts/build_debug_tests.md).

> **Scope note.** This folder is documented by **reasoning density, not file count** — the same principle
> [`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md) established. Two scripts are 76% of the folder
> (`new_file.py` at 1142 lines, `check_warnings.py` at 462) and get their own docs; `build_debug_tests.py`
> gets one despite being 72 lines because it is shared infrastructure carrying two hard-won build lessons.
> The remaining six are thin wrappers whose reasoning is shared and lives here, in the catalogue below.

## Role
The project's developer tooling: launching debug builds, scaffolding new files, running the test systems, and handing tool output to Claude for judgement.

## Design reasoning

**All Python 3, all run from the project root**, invoked as `python scripts/<name>.py` or through CLion
External Tools. The folder was PowerShell first and migrated to Python at `c4901a0` — portability across the
CLion/terminal split, and because the scaffolding work that followed would have been painful in PowerShell.

**Three tiers, with different purposes and different lifetimes.**

| Tier | Scripts | Purpose |
|---|---|---|
| **Dev-loop launchers** | `launch_host_debug.py`, `launch_standalone_debug.py`, `build_release_vst3.py` | Build and run the plugin the way a developer wants it right now. Thin by design. |
| **Build helpers** | [`build_debug_tests.py`](docs/human-documentation/scripts/build_debug_tests.md) | Shared, not run directly — imported by the test wrappers. |
| **Checkers** | `run_screenshot_tests.py`, `run_null_tests.py`, `run_pluginval.py`, [`check_warnings.py`](docs/human-documentation/scripts/check_warnings.md) | Run a real tool, capture raw output, exit non-zero on failure. |
| **Authoring tools** | [`new_file.py`](docs/human-documentation/scripts/new_file.md), `manage_lessons.py` | Create or maintain project artifacts, enforcing conventions mechanically. |

**Tool discovery is defensive and consistent.** Several scripts look for `cmake`/`ninja`/`clang-tidy`/`claude`
on `PATH` first, then fall back to CLion's bundled copies via a glob over
`C:\Program Files\JetBrains\CLion*\...`. The reasoning: these tools are all *already present* on the
development machine as part of CLion, so requiring separate installs and PATH edits would be friction for no
benefit. It is also why `CLAUDE.md`'s dependency table lists bundled locations alongside download links.

**Checkers exit with the underlying tool's exit code and print its raw output.** No reformatting, no
summarizing. That makes them usable three ways without a mode flag — directly by a developer, by CI, and by
an agent — because all three read the same thing.

**Test wrappers build Debug; `run_pluginval.py` builds Release.** The three JUCE-side systems test logic and
rendering correctness, where Debug is fine and faster to iterate. pluginval validates *the artifact that
actually ships*, so it must be the Release build or it is validating something else.

### The agent-integration layer — design versus reality

The design (archived at `docs_old/plans/2026-07-04_testing-system.md` §9) is: a wrapper runs the tool,
captures raw output, and **on failure only** builds a prompt and calls `claude --print --allowedTools Write`,
which triages the output and writes a dated report. On success it prints a short line and stops — no Claude
call at all. That skip-on-clean rule was a deliberate departure from `check_warnings.py`'s original always-call
behaviour, and `check_warnings.py` was retrofitted to match, because these wrappers run per test iteration
where an unconditional call is felt far more than on an occasional lint pass.

> **⚠ Only `check_warnings.py` actually implements this.** All three test wrappers are **raw tier only** and
> say so in their own docstrings — *"no agent-integration layer yet (that's shared across all four
> testing-system wrappers, see §9, not built yet)."* They build, run, print, and exit. **`docs/test-results/`,
> the report destination that layer was designed to write into, does not exist.** Only
> `docs/clang tidy check/` does, which is `check_warnings.py`'s own.
>
> So `check_warnings.py` is simultaneously **the origin of the pattern and its only implementation** — the
> shared layer was designed by generalizing from it and then never built. Anyone reading the plan, or the
> `Tests/_module.md` description of "agent-invokable", should read this as **the intended shape, not the
> current state**.

### The baseline-approval workflow

Both regression systems share a deliberate three-step loop, and it spans the scripts and the C++ runners:

1. **A changed render fails.** `--details` writes the artifacts — a new-render PNG and a diff overlay, or a
   new-render WAV and the ten worst-differing windows.
2. **A human (or an agent reading the images) judges.** Nothing is automatic here, and that is the point.
3. **`--approve <key|index>` promotes** the fresh render to the baseline.

**A first-ever capture reports `NEW` and counts as a failure**, so even the initial baseline passes through
step 2. The property this protects: a regression system that silently rebaselines cannot detect regressions.
The approval logic itself lives in the runners — see [`docs/human-documentation/src/Tests/ScreenshotTestRunner.md`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md)
and [`docs/human-documentation/src/Tests/NullTestRunner.md`](docs/human-documentation/src/Tests/NullTestRunner.md) — the scripts only pass the flag through.

## History & evolution

**The folder began as PowerShell and was migrated to Python at `c4901a0`** (2026-06-28), which introduced
seven of the ten scripts at once alongside the config architecture and the clang-tidy pipeline.

**The testing wrappers arrived a week later**, one per system as each landed: `run_screenshot_tests.py`
(`d66c8ea`), `run_pluginval.py` (`960343d`), then `run_null_tests.py` and the shared `build_debug_tests.py`
(`51ebb70`) — the commit that completed the testing-system plan.

**`check_warnings.py` was retrofitted** with the skip-on-clean rule after the testing-system session
generalized its pattern. It is the only place that generalization was ever applied.

**Portability fixes came from real breakage**, not from foresight: `cb3710c` made script paths portable
(cmake discovered from PATH, the plugin host resolved relative to the `lib/JUCE` submodule), and `00dbac6`
fixed `launch_host_debug` to fall back to CLion's bundled cmake — both after the scripts failed on a machine
or configuration that differed from the one they were written on.

## Open questions / friction with Plugin-vision

- **The agent-integration layer is designed and unbuilt** for three of four checkers (above). Either build
  it or stop describing the wrappers as agent-integrated.
- **`run_unit_tests.py` does not exist.** `build_debug_tests.py`'s own docstring anticipates it — "shared by
  `run_screenshot_tests.py`, `run_null_tests.py`, and (later) `run_unit_tests.py`" — and `CLAUDE.md` lists it
  as future. So the unit tests are the one system with no wrapper, runnable only by invoking
  `Addictive_Tests.exe unittest` directly.
- **These scripts are the *external* counterpart to a planned *internal* system.** [`docs/plugin-vision.md`](docs/plugin-vision.md)
  §14's in-plugin command window is meant to drive config edits, skin management and a test runner from
  inside the plugin. The overlap with this folder is unexamined — whether the command window calls these
  scripts, duplicates them, or replaces them is undecided.
- **`new_file.py` is not extended to scaffold documentation.** Deliberate, per `_process.md`'s "Scaffolding
  new files" section — but it means a new component gets its config wired automatically while its
  design-reasoning doc is created by hand or not at all.
- **Windows-only in practice.** CLion glob paths, `vcvarsall.bat`, `.exe` suffixes and drive-letter paths are
  assumed throughout. Fine today; relevant if the open-source cut invites contributors.

## Reference

One line per script. The three with their own docs are linked.

- [`docs/human-documentation/scripts/new_file.md`](docs/human-documentation/scripts/new_file.md) — **1142 lines.** Creates a `.h`/`.cpp` pair from templates and, for
  `--type component`, runs a full config-scaffolding interview that also writes `<Name>Config.h` and wires
  [`ConfigKeys.h`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md)/[`ConfigFactory.h`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md)/`ConfigFactory.cpp`.
- [`docs/human-documentation/scripts/check_warnings.md`](docs/human-documentation/scripts/check_warnings.md) — **462 lines.** Runs clang-tidy over files changed since a ref,
  then calls Claude to triage the warnings into a dated fix plan. The origin of the agent-invokable pattern.
- [`docs/human-documentation/scripts/build_debug_tests.md`](docs/human-documentation/scripts/build_debug_tests.md) — **72 lines.** Shared helper (not run directly): builds
  `Addictive_Tests` in Debug into its own dedicated build dir, always reconfiguring, and locates the exe
  across both possible output paths.
- `manage_lessons.py` — **127 lines.** Add, list, filter and search `docs/lessons.md` entries
  (`--action add|list|search`, `--tags`, `--files`, `--desc`, `--query`). Exists so lesson entries keep a
  consistent shape rather than being hand-appended.
- `run_null_tests.py` — **62 lines.** Builds via `build_debug_tests`, runs the `nulltest` subcommand. Accepts
  a test-case JSON path, `--index`, `--details`, `--approve`, and `--write-default-preset`. Raw tier only.
- `run_pluginval.py` — **61 lines.** Builds `Addictive_VST3` in **Release** (reusing `build_release_vst3.py`)
  and runs pluginval at strictness level 5. Requires pluginval on PATH; not bundled. Raw tier only.
- `launch_host_debug.py` — **52 lines.** Builds `Addictive_VST3` (Debug) and opens JUCE's AudioPluginHost with
  the plugin loaded, for live testing against a real host.
- `run_screenshot_tests.py` — **51 lines.** Builds via `build_debug_tests`, runs the `screenshot` subcommand.
  Accepts `--key`, `--details`, `--approve`. Raw tier only.
- `build_release_vst3.py` — **50 lines.** Release CMake build of `Addictive_VST3`, reporting the output path.
  Reused by `run_pluginval.py` rather than duplicated.
- `launch_standalone_debug.py` — **45 lines.** Builds `Addictive_Standalone` (Debug) and launches the exe
  directly — the fastest loop, with no host in the way.

## Source files

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`scripts/build_debug_tests.py`](scripts/build_debug_tests.py)
- [`scripts/check_warnings.py`](scripts/check_warnings.py)
- [`scripts/new_file.py`](scripts/new_file.py)
