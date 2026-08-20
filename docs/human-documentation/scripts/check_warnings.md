# check_warnings.py

## Related docs
- Module doc: [`docs/human-documentation/scripts/_module.md`](docs/human-documentation/scripts/_module.md) — including the design-versus-reality gap this script sits at the centre of.
- Its output folder: `docs/clang-tidy-check/` (dated fix plans).
- [`docs/conventions.md`](docs/conventions.md) — the coding conventions the warnings are judged against.
- The wrappers that copy its shape: [`docs/human-documentation/scripts/build_debug_tests.md`](docs/human-documentation/scripts/build_debug_tests.md) and the test runners in [`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md).

## Role
Runs clang-tidy over the C++ files changed since a git ref, then calls Claude to judge each warning and write a dated fix plan.

## Design reasoning

**This is the original agent-invokable tool, and every test wrapper's design descends from it.** The shape —
a Python driver runs a real tool, captures raw output, and hands it to `claude --print` for judgement rather
than trying to interpret it — was established here first and then generalized into the testing system's §9
layer. **That generalization was never implemented**, so this script remains both the pattern's origin and
its only instance; see [`docs/human-documentation/scripts/_module.md`](docs/human-documentation/scripts/_module.md).

**The division of labour is the point: the script decides *what to look at*, Claude decides *what matters*.**
clang-tidy emits warnings uniformly, but their significance is not uniform — some are real bugs, some are
stylistic noise against this project's own conventions, some are false positives from JUCE macros. Encoding
that judgement in Python would mean maintaining a rules list that drifts from `docs/conventions.md`. Handing
it to a model with the conventions available keeps the judgement where the reasoning is.

**Changed-files-only by default.** `--since main` is the default scope, with `--all` for a first run and
`--since HEAD` for unstaged work. Running clang-tidy across the whole tree every time would be slow enough
to stop being run at all — and the warnings that matter are the ones just introduced.

**Skip Claude entirely on a clean run.** If clang-tidy reports nothing, the script prints
*"No warnings found. Nothing to fix -- skipping Claude review."* and exits 0 without an API call. This was a
**retrofit**, added when the testing-system session settled the rule for the wrappers it was modelling — the
original always invoked Claude. The reasoning generalizes: a checker that costs something every run gets run
less often, so the cost must land only on the runs that need it.

**The prompt is passed via stdin, not argv.** A Windows command-line length limit made the obvious approach
fail once the warning text grew — a lesson the testing-system plan explicitly carries forward to every
wrapper that would embed raw output in a prompt.

**Authentication is checked, and repaired, on every run.** `claude auth status` runs first; if not signed in,
the script launches `claude auth login`'s interactive browser flow *before* doing any work. Discovering an
auth failure after a full clang-tidy pass would waste the expensive part of the run.

**Tool discovery is four-way and defensive**, in the folder's usual style: cmake, ninja, clang-tidy and
claude are each looked for on `PATH`, then in CLion's bundle (or `~/.local/bin`, then the Desktop app bundle,
for claude). All four are already on the development machine; requiring manual PATH setup would be friction
for nothing.

### The `compile_commands.json` problem — and a fast path that never fires

clang-tidy cannot resolve JUCE includes without a compilation database. The script's stated strategy is:

1. **Prefer `cmake-build-debug/compile_commands.json`** — "always the preferred source, it's already there
   if you've built in CLion."
2. **Otherwise configure `cmake-build-clang-tidy/`** with Ninja + MSVC via `vcvarsall.bat`, and build it once
   so `juceaide` generates `JuceHeader.h` and `BinaryData.h` — without which clang-tidy cannot parse a single
   file. That directory is owned entirely by this script and is safe to wipe.

> **⚠ Step 1 never actually triggers.** Both of this project's build directories use the **Visual Studio
> generator**, and VS ignores `CMAKE_EXPORT_COMPILE_COMMANDS` — only Ninja and Makefile generators honour it.
> So `compile_commands.json` is never produced there, the fast path silently misses every time, and every run
> falls through to the slower auto-configure. Confirmed from each directory's `CMakeCache.txt` and recorded
> in `docs/lessons.md` and `CLAUDE.md`. **Flagged as a latent inefficiency, deliberately not fixed** — it
> costs time, not correctness.

**MinGW is not an option, and the script says so.** JUCE 8 hard-errors on it (`#error "MinGW is not
supported"`), which is why the fallback goes to the trouble of an MSVC environment via `vcvarsall.bat`
rather than using a simpler toolchain.

**A known escape hatch is documented in the file rather than handled.** If clang-tidy rejects MSVC-specific
flags with "unknown argument", the fix is to uncomment `--extra-arg=--driver-mode=cl` in `run_clang_tidy()`.
Left as a commented line with instructions instead of auto-detected — the condition is rare and
machine-specific, and a wrong auto-detection would be harder to diagnose than a documented one-line edit.

## History & evolution

**Created 2026-06-28** (`c4901a0`) alongside the config architecture and the migration of the whole scripts
folder from PowerShell to Python. It arrived with `.clang-tidy` as one unit — the linting configuration and
its driver were designed together.

**It was retrofitted once, and that retrofit is the interesting part.** The 2026-07-04 testing-system session
designed the shared agent-integration layer *by generalizing this script*, and in doing so decided the
skip-on-clean rule. The decision was then applied **backwards** into this script, since the reasoning held
here too. So the influence ran in both directions: this file shaped the design of the testing wrappers, and
the design then changed this file.

**The output folder was `docs/clang tidy check/` until 2026-08-20**, the last spaced folder name under
`docs/`. It outlived the doc-root rename because its path is hardcoded here — twice — so renaming it was a
code change rather than a documentation one. It was harmless only while the folder stayed empty: the first
generated report that anything linked to would have broken exactly as the doc tree's links did.

**This script did not run at all on the developer's Python until the same day.** It is 3.9.5 here, and
`_get_msvc_env()`'s `dict | None` annotation is a PEP 604 runtime `TypeError` at *import* time on 3.9 — so
the module raised before `main()` was ever reached, whatever arguments it was given. Fixed with
`from __future__ import annotations`, which `new_file.py` already carried. Worth knowing when adding
annotations to any script here: the target is 3.9, not "current Python".

**`docs/clang-tidy-check/` is deliberately a separate folder** from the `docs/test-results/` the testing
wrappers were designed to write into — different report categories, not one shared bucket. Notably, the
second folder was never created, because the layer that would write to it was never built.

## Open questions / friction with Plugin-vision

- **The `compile_commands.json` fast path is dead** (above). Either make one build dir Ninja-generated, or
  drop the branch and document the auto-configure as the only path — the current state describes a
  preference that never applies.
- **It is the only checker that calls Claude**, despite being the model for three others. That asymmetry is
  worth resolving in one direction or the other.
- **The output is a *plan*, not a fix.** Claude writes a dated fix plan to `docs/clang-tidy-check/`; applying
  it is manual. Reasonable for warnings needing judgement, but it means the loop only closes if someone reads
  the plan.
- **No agent-facing summary of what it decided.** Reports accumulate as dated files with no index or status,
  so "which warnings are still outstanding" is answered by reading every report.
- **Overlap with the planned in-plugin command system** ([`docs/plugin-vision.md`](docs/plugin-vision.md)
  §14) is unexamined, as for the whole folder.

## Reference

Grouped as the file itself is, by section comment.

**Module-level:** `PROJECT_ROOT`, `CLION_BUILD_DIR` (`cmake-build-debug`), and the docs output directory.

**Tool discovery**
- `_clion_glob(pattern) -> list[str]` — recursive glob under CLion's install root; the shared basis for the
  fallbacks below.
- `find_cmake() -> str`, `find_ninja() -> str`, `find_clang_tidy() -> str` — `PATH` first, then CLion's
  bundle, then exit with an install hint.
- `find_claude() -> str` — `PATH`, then `~/.local/bin`, then the Desktop app bundle.

**Authentication**
- `_is_logged_in(claude) -> bool` — runs `claude auth status`.
- `ensure_logged_in(claude) -> None` — triggers the interactive `claude auth login` browser flow when not
  signed in; runs before any work.

**`compile_commands.json`**
- `_get_msvc_env() -> dict | None` — captures the environment `vcvarsall.bat` sets up, for the Ninja+MSVC
  configure.
- `_configure_tidy_build() -> None` — configures and one-time-builds `cmake-build-clang-tidy/`, so `juceaide`
  produces `JuceHeader.h`/`BinaryData.h`.
- `ensure_compile_commands() -> Path` — the two-step strategy above; in practice always takes step 2.

**Core logic**
- `get_all_cpp_files() -> list[str]` — every `.h`/`.cpp` under `src/`, for `--all`.
- `get_changed_cpp_files(since) -> list[str]` — the git diff against the given ref (default `main`).
- `run_clang_tidy(clang_tidy, files, compile_commands) -> str` — runs the tool and returns raw output, or the
  sentinel `'(no warnings found)'`. Holds the commented `--extra-arg=--driver-mode=cl` escape hatch.

**Entry point**
- `main()` — parses `--all`/`--since`, ensures auth and a compilation database, selects files, runs
  clang-tidy, **exits 0 immediately if clean**, and otherwise builds a dated output path and invokes
  `claude --print --allowedTools Write` with the prompt on stdin.

## Source files

**Documents this file:**
- [`scripts/check_warnings.py`](scripts/check_warnings.py)
