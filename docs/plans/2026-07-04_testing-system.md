# Testing System — Architecture Walkthrough & Rollout Plan

Planning session output, 2026-07-04. This is the architectural walkthrough for the next big
feature sprint (after the Graphics human-documentation project wraps up) — not yet a
fully-detailed, grilled implementation plan like `2026-07-04_state-color-config-refactor.md`.
Treat this as the map; a dedicated `/grill-me` pass on whichever system gets built first should
produce the actual implementation-ready plan for it.

**Source of the ask** — `TODO.txt`'s last point: *"Expand automated, agent invokable, testing for
rendering audio & rendering UI screenshots to compare against older screenshots when refactoring
graphics code. Also, we should be able to clearly isolate individual components of the plugin's
codebase as a whole for unit testing (more geared towards non UI stuff). If other testing methods
are interesting to apply to this project exist those should be discussed too."* This plan answers
all four parts of that: audio rendering regression, UI screenshot regression, isolated unit
testing, and one more system worth adding (`pluginval`). It also folds in `docs/plugin-vision.md`
§11 (Null Testing System) and §16's dev-priority slot 3 for it — that section already specifies
most of the audio-regression system's shape; this plan makes it concrete and adds the three
systems Plugin-vision doesn't cover.

---

## 1. Four systems, one shared integration pattern

Each system below produces **raw, textual/numeric output** (pass/fail, a diff, a warning list).
None of them need to *understand* that output themselves — they hand it to Claude non-interactively
for judgment, exactly the way `scripts/check_warnings.py` already does for clang-tidy today. That
script is the working precedent for "agent invokable": a Python driver runs the real tool, captures
its raw output, and calls `claude --print --allowedTools Write` with a prompt instructing Claude to
triage the output and write a dated report. Every system below reuses that exact shape rather than
inventing a new one.

- [ ] **1.1 — JUCE `UnitTest`**: isolated, non-UI unit tests for pure logic (`ColorManager`,
  `ConfigFactory`, `Cordic`, parameter math, etc.) — TODO.txt's "isolate individual components...
  for unit testing" ask.
- [ ] **1.2 — Null Testing System**: headless audio rendering against baseline WAVs — TODO.txt's
  "rendering audio" ask, and `plugin-vision.md` §11.
- [ ] **1.3 — UI screenshot regression**: headless component rendering + image diffing —
  TODO.txt's "rendering UI screenshots" ask.
- [ ] **1.4 — `pluginval`**: third-party automated VST3/AU validator — not asked for by name, but
  fits "if other testing methods are interesting... those should be discussed."

---

## 2. System 1 — JUCE `UnitTest` for isolated unit testing

JUCE ships `juce::UnitTest`/`juce::UnitTestRunner` in `juce_core` — already linked, zero new
dependency, and the idiomatic JUCE way to do this (matches the project's existing "stay
JUCE-native before reaching for a third-party library" pattern).

- [ ] Add a new `src/Tests/` folder (auto-globbed like every other `src/` folder) holding one
  `UnitTest` subclass per system under test — e.g. `ColorManagerTests.cpp`,
  `ConfigFactoryTests.cpp`, `CordicTests.cpp`. Each self-registers via JUCE's static-instance
  pattern (`static ColorManagerTests colorManagerTests;`), so no manual test registry to maintain.
- [ ] Good early candidates, since they're pure logic with no JUCE `Component`/audio-thread
  involvement: `ColorManager`/`FontManager` key resolution, `ConfigFactory`'s 14 get/set pairs
  round-tripping, `Cordic`'s trig approximation accuracy against `std::sin`/`std::cos`,
  `StateColorConfig`'s fallback chain (and, once built, its Phase-1-refactored `State` map
  version).
- [ ] Needs a place to actually run: see the console-app target in §5 — `juce::UnitTestRunner`
  needs a `main()` that constructs it, calls `runAllTests()`, and turns pass/fail into a real
  process exit code (JUCE's runner doesn't do this for you by default).
- [ ] Output format for the agent layer: JUCE's `UnitTestRunner` logs via `logMessage()` — capture
  that into a string buffer instead of `std::cout`, so the wrapper script gets clean structured
  text (test name, pass/fail, failure message) to hand to Claude on a failure.

## 3. System 2 — Null Testing System (audio rendering regression)

`plugin-vision.md` §11 already specifies the test-case format and the core idea; this section
makes the harness itself concrete.

- [ ] **Blocked on preset serialization** (`plugin-vision.md` §16 priority 2) for its real form —
  the JSON test case (`{preset, tests: [{note, duration, baseline}]}`) *is* a preset reference,
  and there's no preset system yet. Two options, pick one before starting:
  - [ ] (a) Build a minimal placeholder preset format now (just enough state to reconstruct an
    `OvertoneEngine` instance) so the null-testing harness and its baselines can exist today, then
    migrate test cases to the real preset format once it lands — extra migration work later, but
    unblocks testing immediately.
  - [ ] (b) Wait for real preset serialization to land first, build null testing directly on top
    of it — no throwaway format, but testing stays blocked until priority 2 is done.
- [ ] Harness shape: a small headless console app that (1) loads a JSON test case, (2) constructs
  the plugin's real `AudioProcessor` (reuse `PluginProcessor` directly — never touches
  `PluginEditor`/GUI), (3) loads the referenced preset into it, (4) synthesizes a MIDI note-on at
  the specified pitch for `duration` seconds via repeated `processBlock()` calls at a fixed sample
  rate/block size, (5) writes the rendered audio to a `juce::AudioFormatWriter` (WAV), (6) diffs
  the render against the baseline WAV.
- [ ] **Diff tolerance, not exact match.** Floating-point audio rendering can differ by tiny
  amounts across compilers/CPUs/denormal handling without being a real regression. Use a numeric
  threshold — e.g. per-sample absolute difference summed/RMS'd across the buffer, flagged only
  past some tolerance — rather than requiring byte-identical WAVs. The exact threshold is a
  decision for the implementation plan, not this walkthrough — needs a few real baselines to
  calibrate against.
- [ ] Baselines live in a new top-level `tests/audio/` folder: one `.json` test case +
  one or more baseline `.wav` files per case. Keep this outside `src/`/`res/` — it's test fixture
  data, not shipped with the plugin.
- [ ] `plugin-vision.md` §18's demo scope already names the first real target: "batch runner
  against at least two test cases for the `OvertoneGenerator`" — a good literal first milestone.

## 4. System 3 — UI screenshot regression testing

Nothing in `plugin-vision.md` covers this yet; it's purely from TODO.txt. The project's
config-driven UI architecture makes this unusually easy: every `Components/`/`Units/` widget is
built from exactly one `ConfigKeys::XxxType` key, so a full visual regression suite can be
generated mechanically rather than hand-written per widget.

- [ ] Rendering a component off-screen needs no real window: `juce::Component::setBounds()` +
  `createComponentSnapshot()` produces a `juce::Image` without ever calling `addToDesktop()`.
  Still needs a `juce::ScopedJuceInitialiser_GUI` alive in the console app (see §5) for the
  graphics context to exist at all headlessly.
- [ ] Harness loops every `ConfigKeys::XxxType` enum this project already has one-line-documented
  in `ConfigKeys.md` (see the human documentation work from earlier today) — for each key,
  construct the matching component, size it to a representative bounds, and snapshot it once per
  interaction state that's meaningfully different in `paint()` (idle/hover/select, where a
  `StateColorConfig` role differs — see the hover-state cache work from
  `docs/plans/2026-07-04_state-color-config-refactor.md` Phase 3.2, since forcing a component into
  a specific state to screenshot it will need that `pressed`/`hovering` flag surface to be
  poke-able, not just mouse-event-driven).
- [ ] Save each snapshot as PNG (`juce::PNGImageFormat`) under `tests/screenshots/<ComponentType>/
  <KeyName>_<state>.png`. First run of any given key/state establishes the baseline; later runs
  diff against it.
- [ ] **Diffing**: no new image-diff dependency needed — compare `juce::Image` pixel-by-pixel
  (both images are generated by the same renderer, so no compression-artifact noise to tolerate
  the way a photo-diff tool would need to). Flag a key/state pair when more than some small
  percentage of pixels differ beyond a per-channel tolerance (anti-aliasing/font-hinting can
  legitimately differ by a pixel or two at edges without being a real regression).
- [ ] **This is exactly the kind of result Claude should judge, not a hard pass/fail script.** A
  flagged diff might be an actual bug, or it might be an intentional style change from the same
  session's other work (e.g. after implementing the font-height standardization from
  `Components/_module.md`'s Open questions, *every* text-rendering widget's screenshot will
  legitimately change size). The agent layer (§6) is what makes this genuinely useful instead of
  just noisy — feed Claude the diff images (or a cropped side-by-side) plus "what changed in this
  session" context, and have it write a judgment per flagged diff rather than a human eyeballing
  dozens of PNGs.

## 5. System 4 — `pluginval` (worth adding, not explicitly asked for)

[`pluginval`](https://github.com/Tracktion/pluginval) is the standard JUCE-ecosystem automated
plugin validator (built by Tracktion, the JUCE maintainers themselves) — it headlessly loads a
built VST3/AU, and stress-tests it: parameter automation at odd times, rapid sample-rate/block-size
changes, thread-safety probes, background-thread parameter access, and other host-edge-case bugs
that are easy to introduce without ever noticing in normal use/testing.

- [ ] Download the prebuilt `pluginval` binary (or build from source) — it's a standalone CLI tool,
  not a library to link against, so no CMake integration needed beyond knowing its path.
- [ ] Invocation is a single command against the built VST3: `pluginval --strictness-level <1-10>
  --validate "path/to/Addictive.vst3"`, non-zero exit code on failure — directly scriptable and
  directly agent-invokable (same wrapper pattern as everything else here).
- [ ] Cheapest system to add of the four — no new test-fixture data, no new CMake target, just a
  wrapper script (`scripts/run_pluginval.py`) that builds the VST3 (reusing
  `build_release_vst3.py`'s existing build logic) and runs `pluginval` against it.

## 6. The agent-integration layer (shared)

One pattern, reused four times — same shape as `scripts/check_warnings.py`:

1. A Python wrapper script runs the real tool/harness/binary and captures its raw output
   (stdout, an exit code, a numeric diff summary, or — for screenshots — a list of flagged
   image pairs with file paths).
2. The script builds a prompt embedding that raw output plus task-specific judgment instructions,
   and calls `claude --print --allowedTools Write` (passed via stdin, not argv — the same
   Windows command-line-length lesson `check_warnings.py` already hit).
3. Claude triages the results and writes a dated report — new folder `docs/test-results/` (sibling
   to `docs/clang tidy check/`, not reusing that folder since it's a different report category),
   e.g. `docs/test-results/2026-07-10_null-test-results.md`.
4. Exit code from the wrapper script reflects whether the *raw* tool found failures (for CI/manual
   use without invoking Claude at all) — the Claude step is a triage/summary layer on top, not a
   replacement for a real pass/fail signal.

- [ ] One wrapper script per system: `scripts/run_unit_tests.py`, `scripts/run_null_tests.py`,
  `scripts/run_screenshot_tests.py`, `scripts/run_pluginval.py` — kept separate rather than one
  mega-script, matching the existing one-script-per-concern pattern in `scripts/`.
- [ ] Consider a thin `scripts/run_all_tests.py` later that calls all four in sequence and produces
  one combined summary report, once all four individually exist and are stable — not a day-one
  requirement.

## 7. Build-system prerequisite (a real decision, not a detail)

Three of the four systems need a way to run plugin logic **headlessly**, without the actual VST3/
Standalone plugin-format wrapper `juce_add_plugin` generates. Today `CMakeLists.txt` globs
everything under `src/` into one `Addictive` plugin target — there's no separate way to link
`Core`/`Generators`/`Graphics` logic into a different, non-plugin executable.

- [ ] **Decision needed before implementation starts**: split the current single glob into a
  shared library target (e.g. `AddictiveCore`, containing everything except `PluginProcessor.h/
  .cpp` and `PluginEditor.h/.cpp` — the actual plugin-format entry points) that both the existing
  `Addictive` plugin target and a new `juce_add_console_app(Addictive_Tests ...)` target link
  against. This is the cleanest option but is a real (if mechanical) `CMakeLists.txt` restructure,
  worth its own small implementation-plan pass rather than deciding it inline here.
- [ ] The null-testing harness additionally needs `PluginProcessor` itself (to drive real
  `processBlock()` calls) — decide whether `PluginProcessor.h/.cpp` moves into `AddictiveCore` too
  (simplest — nothing about it actually requires the plugin-wrapper macros) or stays
  plugin-target-only and gets duplicated/adapted for the test target (more isolation, more upkeep).

## 8. Suggested build order

1. [ ] §7's CMake split (`AddictiveCore` + `Addictive_Tests` console target) — everything else
   depends on this existing.
2. [ ] System 1 (JUCE `UnitTest`) — cheapest, no fixture data, proves the console-app target works
   at all before anything audio- or graphics-specific is built on top of it.
3. [ ] System 4 (`pluginval`) — nearly free once `build_release_vst3.py` already works; do it early
   for the value/effort ratio even though it's not blocking anything else.
4. [ ] System 3 (UI screenshots) — no external blocking dependency, and directly useful for the
   *next* sprint after this one (the console/command system, §9) touches a lot of new UI.
5. [ ] System 2 (Null Testing) — last, since it's blocked on the preset-serialization decision in
   §3 either way.

---

## 9. What comes after this

**Next big feature sprint after this testing system: the console & command window system**
(`plugin-vision.md` §10, §16 priority 1 — logging + command window, top of the dev priority
stack). Noting it here now so it isn't lost: once the testing system above exists, the console/
command system should get test coverage baked in from the start (unit tests for the command
parser, screenshot baselines for the new `TerminalTextDisplay`/`TypableTextField`/`MenuFolder`
components from `TODO.txt`) rather than retrofitted after the fact the way this plan is doing for
the existing UI.
