# Testing System — Architecture Walkthrough & Rollout Plan

Planning session output, 2026-07-04. Grilled the same day — every architectural decision below was
resolved through a `/grill-me` interview, so unlike the original walkthrough draft, this is now
implementation-ready per system rather than just a map. `docs/lessons.md`/`docs/conventions.md`
should get entries pulled from the settled decisions below once implementation actually starts
(see "Documentation maintenance" in `CLAUDE.md`).

**Source of the ask** — `TODO.txt`'s last point: *"Expand automated, agent invokable, testing for
rendering audio & rendering UI screenshots to compare against older screenshots when refactoring
graphics code. Also, we should be able to clearly isolate individual components of the plugin's
codebase as a whole for unit testing (more geared towards non UI stuff). If other testing methods
are interesting to apply to this project exist those should be discussed too."* This plan answers
all four parts of that: audio rendering regression, UI screenshot regression, isolated unit
testing, and one more system worth adding (`pluginval`). It also folds in `docs/plugin-vision.md`
§11 (Null Testing System) and §16's dev-priority slot 3 for it.

---

## Status

- **Last completed**: §5 — System 2 (Null Testing), the last system in the build order (2026-07-05).
  Built `src/Tests/NullTestRunner.h`/`.cpp` (loads a JSON test-case file, renders each entry through
  a real, freshly-constructed `AddictiveAudioProcessor`, diffs against a baseline WAV), wired
  `Main.cpp`'s `nulltest <file> [--index <n>] [--details] [--approve <n>]` and a
  `--write-default-preset <path>` fixture-authoring helper, and `scripts/run_null_tests.py` (raw
  wrapper tier; extracted the shared "build Addictive_Tests Debug" logic both this and
  `run_screenshot_tests.py` need into `scripts/build_debug_tests.py`, now that a second consumer
  existed). Concrete fixtures built to satisfy `plugin-vision.md` §18's demo target ("batch runner
  against at least two test cases for the OvertoneGenerator"): `tests/presets/init_overtone.xml`
  (default-state preset, via the new helper), `tests/settings/default.json`/`high_oversampling.json`
  (1x/8x), and `tests/audio/overtone_tests.json` (the plan's own C4-sustain/A4-8x-oversampling
  example, verbatim). Both cases' baselines approved; a clean re-run reports both `PASS` at exactly
  `0.000000` RMS diff. **`--all` matrix mode deliberately not built** — its note/duration/sampleRate
  defaults and baseline-naming scheme were never pinned down in the plan and explicit test-case
  files (built above) are the real first deliverable; flagged in Known Issues rather than guessed.
  **Two real bugs found and fixed while calibrating the first baselines**: (1) baselines were
  originally written as 16-bit int WAV, which silently hard-clips `OvertoneEngine`'s raw float
  output (peaks around 1.23, comfortably past +/-1.0 for the default preset) — every fresh render
  then "failed" against the clipped baseline by a small but fully deterministic amount. Fixed by
  storing baselines as 32-bit float WAV instead (lossless regardless of how hot the engine runs) —
  see `docs/lessons.md`. The clipping itself is a DSP gain-staging matter, not a harness bug — not
  fixed, flagged in Known Issues below, same "found via the new test system, deliberately not
  fixed here" precedent as the `Cordic::cos()` bug. (2) `cmake --build <dir> --target Addictive_Tests`
  against the Visual Studio generator bypasses the `.sln`'s `ZERO_CHECK` target, so adding
  `NullTestRunner.cpp`/`.h` under `src/Tests/` didn't trigger a reconfigure and the build silently
  kept linking the stale project file (unresolved-external linker errors, not a missing-file
  error) — `scripts/build_debug_tests.py` now always reconfigures before building rather than
  trying to detect whether one is needed; also fixed retroactively for `run_screenshot_tests.py`
  now that it shares the same helper. See `docs/lessons.md` for both entries.
- **Next**: none — this was the last system in the build order (§11 is now fully ticked, 7/7). The
  four systems TODO.txt asked for (§1.1–§1.4) all exist in some form. Remaining, deliberately
  deferred work: §9 (the shared Claude-triage/agent-integration layer — all three JUCE-side wrapper
  scripts are raw-wrapper-tier only so far), the `--all` null-test matrix mode, and hover/select
  screenshot states (both tracked in Known Issues). Worth asking the user whether to keep building
  those under this same plan or consider the plan itself finished and move it to `docs_old/plans/`
  per `CLAUDE.md`'s plan lifecycle rules — not decided here.
- **Drift/blockers**: None known beyond the items tracked in Known Issues (`Cordic::cos()` bug,
  `OvertoneEngine` default-preset clipping, deferred `--all` mode).

---

## Files to be touched

- `CMakeLists.txt` — add a new `Addictive_Tests` console-app target that links directly against the
  existing `Addictive` shared-code target (no new intermediate library — see §10); exclude
  `src/Tests/**` from `Addictive`'s own source glob; flip `Addictive`'s module linkage from
  `PRIVATE` to `PUBLIC` (§10).
- `src/PluginEntry.cpp` — **new**. Holds only `createPluginFilter()`, extracted out of
  `PluginProcessor.cpp` purely for organizational clarity (§10).
- `src/PluginProcessor.cpp`/`.h` — implement real `getStateInformation`/`setStateInformation`
  (currently empty stubs); stays part of `Addictive` unchanged (§2, §10).
- `src/Core/Serialization/PresetSerializer.h`/`.cpp` — **new**. Plain-text XML read/write for test
  fixtures, packed-binary XML read/write for real user/factory presets (§2).
- `src/Core/Settings/UserSettings.h`, `UserSettingsManager.h`/`.cpp` — **new**. JSON-backed,
  path-supplied-by-caller settings loader; `oversamplingFactor` is its first field (§3).
- `src/Tests/Main.cpp` — **new**. `Addictive_Tests` console app entry point; subcommand dispatch
  (`unittest` / `nulltest` / `screenshot`) (§8).
- `src/Tests/UnitTests/*.cpp` — **new**. One `JUCE::UnitTest` subclass per system under test (§4).
- `src/Tests/NullTestRunner.h`/`.cpp` — **new, built (2026-07-05)**. Audio rendering regression
  harness (§5).
- `src/Tests/ScreenshotTestRunner.h`/`.cpp` — **new, built (2026-07-05)**. UI screenshot regression
  harness (§6), idle-state only.
- `scripts/run_unit_tests.py`, `run_null_tests.py`, `run_screenshot_tests.py`, `run_pluginval.py` —
  **new**. Agent-integration wrapper scripts, one per system (§9). `run_pluginval.py`,
  `run_screenshot_tests.py`, and `run_null_tests.py` exist and are raw-wrapper-tier only (the
  latter two share build logic via the new `scripts/build_debug_tests.py`); `run_unit_tests.py`
  not built yet.
- `scripts/check_warnings.py` — **already edited this session**: skips the Claude call entirely when
  clang-tidy finds nothing, matching the same rule adopted for every new wrapper script here (§9).
- `tests/presets/`, `tests/settings/`, `tests/audio/`, `tests/screenshots/` — **new** fixture folders
  (§2, §3, §5, §6). `tests/screenshots/` now holds 24 approved idle-state baseline PNGs (§6).
  `tests/presets/init_overtone.xml`, `tests/settings/default.json`/`high_oversampling.json`,
  `tests/audio/overtone_tests.json`, and `tests/audio/baselines/*.wav` (2 approved 32-bit float
  baselines) all built (§5).
- `scripts/build_debug_tests.py` — **new**. Shared "build `Addictive_Tests` (Debug), locate its
  exe" helper, extracted once a second wrapper script (`run_null_tests.py`) needed the identical
  logic `run_screenshot_tests.py` already had (§5/§9).
- `tests/bin/` — **new**, gitignored. Fixed build-output location for `Addictive_Tests.exe`, set via
  its CMake target's `RUNTIME_OUTPUT_DIRECTORY` (§10), so the wrapper scripts always find it at the
  same path regardless of which build directory compiled it.
- `docs/test-results/` — **new**. Dated triage reports from the agent-integration layer (§9).

---

## 1. Four systems, one shared integration pattern

Each system below produces **raw, textual/numeric output** (pass/fail, a diff, a warning list).
None of them need to *understand* that output themselves — they hand it to Claude non-interactively
for judgment, exactly the way `scripts/check_warnings.py` already does for clang-tidy today. That
script is the working precedent for "agent invokable": a Python driver runs the real tool, captures
its raw output, and calls `claude --print --allowedTools Write` with a prompt instructing Claude to
triage the output and write a dated report. Every system below reuses that exact shape — with one
deliberate departure settled this session (§9): unlike `check_warnings.py`'s original behavior,
none of these wrappers invoke Claude at all when the underlying tool reports a clean pass —
`check_warnings.py` itself was retrofitted to match: it only calls Claude when clang-tidy
actually reports warnings, not on a 0-warning run.

All three JUCE-side systems (unit tests, null tests, screenshot tests) live in **one console-app
binary**, `Addictive_Tests.exe`, dispatched by subcommand (§8) — not three separate executables.
`pluginval` stays a genuinely separate, third-party prebuilt tool.

- [ ] **1.1 — JUCE `UnitTest`**: isolated, non-UI unit tests for pure logic (`ColorManager`,
  `ConfigFactory`, `Cordic`, the new `PresetSerializer`/`UserSettingsManager`, parameter math, etc.)
  — TODO.txt's "isolate individual components... for unit testing" ask.
- [ ] **1.2 — Null Testing System**: headless audio rendering against baseline WAVs — TODO.txt's
  "rendering audio" ask, and `plugin-vision.md` §11.
- [ ] **1.3 — UI screenshot regression**: headless component rendering + image diffing —
  TODO.txt's "rendering UI screenshots" ask.
- [ ] **1.4 — `pluginval`**: third-party automated VST3 validator — not asked for by name, but
  fits "if other testing methods are interesting... those should be discussed."

---

## 2. The Serializer — preset persistence, resolved this session

This didn't exist as a buildable thing in the original walkthrough — §3 there was "blocked on
preset serialization," deferring to a future planning session. Grilling surfaced that the natural,
already-documented JUCE mechanism (`getStateInformation`/`setStateInformation`, currently empty
stubs at `PluginProcessor.cpp:145-153` — flagged as an unmet documented contract in the
StateColorConfig refactor's research appendix, section A.13/B.10) is cheap enough, and load-bearing
enough for testing, to just build now rather than wait for a full preset-browser system.

**Two container flavors, one underlying `ValueTree`/XML representation** — the split exists because
the two consumers have opposite needs (a host wants an opaque blob; a developer authoring a test
fixture wants a diffable text file):

- **Packed binary XML** (`juce::AudioProcessor::copyXmlToBinary`/`getXmlFromBinary`) — used for
  **real, user-facing persistence**: what `getStateInformation`/`setStateInformation` hand to the
  DAW for session save/reload, and what an eventual preset-browser save/load uses for factory and
  user-saved presets. Nobody hand-edits these, so the format's opacity is a non-issue.
- **Plain-text XML** (`juce::XmlElement::writeTo()`/`juce::XmlDocument::parse()`) — used **only for
  test fixtures**. A developer hand-authors or reviews these, so they need to be readable and
  git-diffable, the same reasoning that originally motivated a JSON-for-presets idea in
  `plugin-vision.md` §8 — dropped in favor of this XML split instead, since it reuses JUCE's own
  idiom rather than inventing a new format. (`plugin-vision.md` §8/§11 need a follow-up edit to
  drop the JSON-for-presets framing — tracked in Status above, not part of this plan's own scope.)

- [x] `PresetSerializer` (`src/Core/Serialization/PresetSerializer.h`/`.cpp`) — one class, two
  method pairs. **Corrected during implementation**: `AudioProcessorValueTreeState::copyState()` is
  non-`const` (it flushes pending updates before returning the copy), so `savePacked`/`saveXmlFile`
  take a non-`const` `juce::AudioProcessorValueTreeState&`, not `const&` as originally sketched here:
  - `juce::MemoryBlock savePacked(juce::AudioProcessorValueTreeState&)` /
    `void loadPacked(juce::AudioProcessorValueTreeState&, const void* data, int size)` — thin
    wrappers around `copyXmlToBinary`/`getXmlFromBinary` + `apvts.copyState()`/`replaceState()`.
    Used by `PluginProcessor::getStateInformation`/`setStateInformation`.
  - `void saveXmlFile(juce::AudioProcessorValueTreeState&, const juce::File&)` /
    `void loadXmlFile(juce::AudioProcessorValueTreeState&, const juce::File&)` — plain-text
    read/write. Used by test fixtures under `tests/presets/*.xml`, and by the Null Testing harness
    (§5) to load a test case's referenced preset.
- [x] Implement `PluginProcessor::getStateInformation`/`setStateInformation` for real, using
  `PresetSerializer::savePacked`/`loadPacked` — closes the currently-unmet JUCE contract and gives
  real DAW session persistence as a side effect, independent of anything test-related.
- [x] Test fixture presets live under `tests/presets/*.xml` — folder created (`.gitkeep`); actual
  fixture files land once a concrete test case needs one (§5).

---

## 3. `UserSettingsManager` — user-scoped settings, resolved this session

Also didn't exist in the original walkthrough. Surfaced while deciding what a null-test baseline
needs to pin down: oversampling factor turned out to be **a user preference, not preset content** —
a sound can be deliberately authored around a specific oversampling setting, but oversampling itself
is "personal to the user" the same way general app preferences are, not something a preset should
carry. This is a real, if small, feature that will be **reused in the actual shipped plugin** (a
future Settings panel), not test-only scaffolding — same "build the real minimal thing, not
throwaway scaffolding" reasoning as the Serializer above.

- [x] `UserSettings` (`src/Core/Settings/UserSettings.h`) — a small struct/class. First field:
  `int oversamplingFactor`. Extensible for future prefs; nothing else needed yet.
- [x] `UserSettingsManager` (`src/Core/Settings/UserSettingsManager.h`/`.cpp`) — single owning
  manager (matching `ConfigFactory`'s existing pattern), JSON-backed (`juce::JSON`, consistent with
  the rest of the codebase's dev-time JSON usage). **Takes a file path as a parameter to `load()`**
  rather than hardcoding a location internally — the real plugin passes
  `juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)` (Documents/Addictive/
  per plugin convention — same location factory presets/skins are expected to live, per
  `plugin-vision.md` §10's `test.render` comment) at startup; the test harness passes whatever
  fixture path a given test case names under `tests/settings/*.json`. Same class either way — only
  the caller-supplied path differs. Not yet wired into `PluginProcessor`'s constructor — not part
  of this step's checkboxes, and nothing reads `oversamplingFactor` for real DSP yet either; that's
  future work once oversampling itself is implemented.
- [x] Test fixture settings files live under `tests/settings/*.json` — folder created (`.gitkeep`).

---

## 4. System 1 — JUCE `UnitTest` for isolated unit testing

JUCE ships `juce::UnitTest`/`juce::UnitTestRunner` in `juce_core` — already linked, zero new
dependency, and the idiomatic JUCE way to do this (matches the project's existing "stay
JUCE-native before reaching for a third-party library" pattern).

- [x] Add a new `src/Tests/UnitTests/` folder (auto-globbed like every other `src/` folder) holding
  one `UnitTest` subclass per system under test — e.g. `ColorManagerTests.cpp`,
  `ConfigFactoryTests.cpp`, `CordicTests.cpp`, `PresetSerializerTests.cpp`,
  `UserSettingsManagerTests.cpp`. Each self-registers via JUCE's static-instance pattern
  (`static ColorManagerTests colorManagerTests;`), so no manual test registry to maintain.
  `StateColorConfigTests.cpp` added too, testing the fallback chain directly against
  hand-constructed instances rather than through `ConfigFactory`.
- [x] Good early candidates, since they're pure logic with no JUCE `Component`/audio-thread
  involvement: `ColorManager`/`FontManager` key resolution, `ConfigFactory`'s 14 get/set pairs
  round-tripping, `Cordic`'s trig approximation accuracy against `std::sin`/`std::cos`,
  `StateColorConfig`'s fallback chain, and — now that they exist — `PresetSerializer`'s round-trip
  (save then load reproduces identical APVTS state, both packed and plain-XML paths) and
  `UserSettingsManager`'s load/default-value behavior. First real run immediately caught a genuine
  bug — see `Cordic::cos()`'s sign error in Known Issues below.
- [x] Runs inside `Addictive_Tests.exe`'s `unittest` subcommand (§8) — `juce::UnitTestRunner` needs
  a `main()` that constructs it, calls `runAllTests()`, and turns pass/fail into a real process exit
  code (JUCE's runner doesn't do this for you by default).
- [x] Output format for the agent layer: JUCE's `UnitTestRunner` logs via `logMessage()` — capture
  that into a string buffer instead of `std::cout`, so the wrapper script gets clean structured
  text (test name, pass/fail, failure message) to hand to Claude on a failure.

---

## 5. System 2 — Null Testing System (audio rendering regression)

`plugin-vision.md` §11 specified the original idea; this session resolved every open question about
its actual shape, using the Serializer (§2) and `UserSettingsManager` (§3) decided above.

**Test-case format**, updated from the original single-file sketch to reflect this session's
decisions:

```json
{
  "tests": [
    {
      "name": "C4 sustain, default oversampling",
      "preset": "tests/presets/init_overtone.xml",
      "settings": "tests/settings/default.json",
      "note": 60,
      "duration": 2.0,
      "sampleRate": 44100,
      "diffWindowSize": "auto",
      "baseline": "tests/audio/baselines/C4_2sec.wav"
    },
    {
      "name": "A4, 8x oversampling stress",
      "preset": "tests/presets/init_overtone.xml",
      "settings": "tests/settings/high_oversampling.json",
      "note": 69,
      "duration": 1.0,
      "sampleRate": 44100,
      "diffWindowSize": 512,
      "baseline": "tests/audio/baselines/A4_1sec_8x.wav"
    }
  ]
}
```

- **`name`** — human-readable label, purely for display (failure reports, `--details` output). Not
  used for selection.
- **Selection/numbering** — no stored ID field. A test's number is simply its **position in the
  `tests` array**, computed at load time, never hand-maintained. Deliberately not durable across
  reordering — acceptable since `--all` composition changes rarely, and this avoids an extra
  maintenance burden on the JSON for a feature only ever used interactively, in-session
  (`nulltest <file> --index 2`).
- **`preset`** — a plain-text XML file (§2), loaded via `PresetSerializer::loadXmlFile`.
- **`settings`** — a JSON `UserSettings` file (§3), loaded via `UserSettingsManager::load(path)`.
  Carries the oversampling factor for this specific test — deliberately separate from the preset.
- **`sampleRate`** — an explicit per-test-case sample rate (e.g. `44100`), passed to
  `prepareToPlay()` before rendering. Made a test-case parameter rather than a fixed constant so a
  bit-exact baseline stays reproducible regardless of host defaults, while still allowing dedicated
  test cases at other rates (e.g. 48000) alongside the default ones.
- **`diffWindowSize`** — `"auto"` (follow the actual `processBlock()` render buffer size — the
  default, and the common case) or an explicit integer sample count, overriding per test case.

**Determinism and random modulators** — the three planned modulator types that are inherently
non-deterministic ("random gater," "random signals," "random pitcher," per `TODO.txt`) resolve this
cleanly: each gets a **user-facing randomization-seed parameter**, saved as part of its own
preset-scoped state (like any other parameter, via the Serializer above) — a real sound-design
feature (a fixed seed is a legitimate creative choice, not just testing scaffolding), which also
happens to make null-testing these modulators fully deterministic for free, since the seed rides
along inside the preset's own APVTS state. No special-casing needed in the test-case format itself.
No such modulator exists yet, so nothing to build here today — this is the rule to follow once one is.

- [x] Harness shape (`src/Tests/NullTestRunner.h`/`.cpp`): (1) loads a JSON test case, (2) for each
  entry: loads the preset (`PresetSerializer::loadXmlFile`) and settings
  (`UserSettingsManager::load`), (3) constructs the plugin's real `AudioProcessor` (reuse
  `AddictiveAudioProcessor` directly via the linked `Addictive` target — never touches
  `PluginEditor`/GUI, a fresh instance per test case rather than reused, so nothing can leak
  between cases),
  (4) calls `prepareToPlay()` with the test case's `sampleRate` and applies the loaded preset +
  settings, (5) synthesizes a MIDI note-on at the specified pitch
  for `duration` seconds via repeated `processBlock()` calls (512-sample blocks), (6) writes the
  rendered audio to a `juce::AudioFormatWriter` (WAV), (7) diffs the render against the baseline WAV.
- [x] **Diff mechanism**: two numbers, computed in one pass — (1) whole-render RMS of per-sample
  absolute difference (the primary pass/fail signal — one number, simple to reason about), and
  (2) with `--details`, the **10 worst-scoring windows** by peak difference (not just the single
  worst) — catches multiple distinct localized regressions (e.g. several bad transients in a
  drum-heavy test) that RMS-averaging across a whole render could otherwise dilute into invisibility.
  Window size is `diffWindowSize` from the test case (§ above). Implemented as a placeholder
  `failThresholdRms = 0.0001`, same "needs calibration against real baselines" caveat as the
  screenshot system (§6) — not exercised yet since both real baselines currently pass at exactly
  `0.0`.
- [x] Baselines live in `tests/audio/baselines/` — one `.wav` per case, referenced by the test
  case's `baseline` field. **Stored as 32-bit float, not 16-bit int** — 16-bit silently hard-clips
  `OvertoneEngine`'s raw output (which regularly exceeds +/-1.0), discovered while calibrating the
  first two baselines (see Status and Known Issues).
- [ ] `--all` mode matrix-expands: runs every preset under `tests/presets/` against every settings
  file under `tests/settings/`, in addition to whatever explicit test-case files exist — the bulk
  "sweep everything" mode, distinct from hand-authored explicit entries. **Deliberately not built**
  — see Known Issues; explicit test-case files (below) are the real first deliverable.
- [x] `plugin-vision.md` §18's demo scope already names the first real target: "batch runner
  against at least two test cases for the `OvertoneGenerator`" — a good literal first milestone.

---

## 6. System 3 — UI screenshot regression testing

Nothing in `plugin-vision.md` covers this yet; it's purely from TODO.txt. The project's
config-driven UI architecture makes this unusually easy: every `Components/`/`Units/` widget is
built from exactly one `ConfigKeys::XxxType` key, so a full visual regression suite can be
generated mechanically rather than hand-written per widget.

- [x] Rendering a component off-screen needs no real window: `juce::Component::setBounds()` +
  `createComponentSnapshot()` produces a `juce::Image` without ever calling `addToDesktop()`.
  Still needs a `juce::ScopedJuceInitialiser_GUI` alive in the console app for the graphics context
  to exist at all headlessly — already there in `Main.cpp` from §4.
- [x] Harness (`src/Tests/ScreenshotTestRunner.h`/`.cpp`) loops every `ConfigKeys::XxxType` enum
  this project already has one-line-documented in `ConfigKeys.md` — for each key, construct the
  matching component, size it to a representative bounds, and snapshot it. **Scoped down during
  implementation (2026-07-05), decided with the user**: idle state only for now, not
  idle/hover/select as originally sketched here. Components deliberately have no test-only
  setters for `pressed`/`hovering` — config and component implementation stay separated by
  design, so hover/select rendering is deferred until the console/command system (§12) exists to
  drive component state through real config changes instead. All 24 current component/unit keys
  (every enum except `StateColorType`, which is a colour role, not a component) are registered,
  each with a hand-picked representative size and, for the two keys needing a real
  `juce::RangedAudioParameter&` (`TextLabelDraggableType`, `TuningType`), backed by a real
  `AddictiveAudioProcessor` the runner owns (never touches `PluginEditor`/GUI, matching the null-test
  system's own approach in §5).
- [x] Save each snapshot as PNG (`juce::PNGImageFormat`) under `tests/screenshots/<ComponentType>/
  <KeyName>_idle.png` (the `_<state>` suffix is hardcoded to `idle` for now, per the scope-down above).
- [x] **Baseline approval is explicit, not auto-accepted on first run.** A key/state with no
  existing baseline is reported as a distinct `NEW` result (not silently promoted to "correct") —
  otherwise a rendering bug present the very first time something is screenshotted would silently
  become the permanent "truth." A separate `--approve <key>` invocation promotes a just-rendered
  `NEW` (or a reviewed, intentional diff) image into the baseline slot. First-ever run (2026-07-05):
  all 24 keys reported `NEW` as expected; spot-checked 3 renders, then approved all 24 as the
  initial baseline set (user decision) — a clean re-run now reports all 24 `PASS` at 0.00%
  differing, confirming render determinism. The `CLAUDE.md` workflow note (run this tool for a
  fresh "before" baseline ahead of UI/UX work) is now added, since the tool exists.
- **Baseline pruning is manual, not automated.** When a `ConfigKeys::XxxType` is removed or renamed,
  its orphaned baseline PNGs aren't auto-deleted by the harness — cleaning up
  `tests/screenshots/<ComponentType>/` after that kind of change is left to manual upkeep.
- [x] **Diffing**: no new image-diff dependency needed — compare `juce::Image` pixel-by-pixel (both
  images are generated by the same renderer, so no compression-artifact noise to tolerate). Flag a
  key/state pair when more than some small percentage of pixels differ beyond a per-channel
  tolerance (anti-aliasing/font-hinting can legitimately differ by a pixel or two at edges) —
  implemented as a placeholder `perChannelTolerance = 6` / `failThresholdPercent = 0.1`, same
  "needs calibration against real baselines" caveat as the null-test system (§5), not exercised yet
  since nothing has produced a real diff to calibrate against. Default (no `--details`): raw
  percentage-differing text output only. With `--details`: additionally writes a new-render PNG
  always, and (only on `Fail`, since there's nothing to diff against on `New`) a diff overlay PNG
  (differing pixels in red against a dimmed baseline) under `tests/screenshots/<ComponentType>/`.
- [ ] **This is exactly the kind of result Claude should judge, not a hard pass/fail script.** A
  flagged diff might be an actual bug, or an intentional style change from the same session's other
  work. With `--details`, the agent layer (§9) has Claude actually `Read` all three images (baseline,
  new render, diff overlay) before writing a verdict per flagged key/state — a bare percentage number
  is close to useless for judging *what* visually changed. **Not built yet** — `scripts/run_screenshot_tests.py`
  is the raw wrapper tier only (builds `Addictive_Tests` Debug, runs the `screenshot` subcommand,
  exits with its exit code), matching `run_pluginval.py`'s own precedent; the shared Claude-triage
  layer (§9) isn't built for any of the three JUCE-side systems yet.

---

## 7. System 4 — `pluginval`

[`pluginval`](https://github.com/Tracktion/pluginval) is the standard JUCE-ecosystem automated
plugin validator (built by Tracktion, the JUCE maintainers themselves) — it headlessly loads a
built VST3, and stress-tests it: parameter automation at odd times, rapid sample-rate/block-size
changes, thread-safety probes, background-thread parameter access, and other host-edge-case bugs
that are easy to introduce without ever noticing in normal use/testing.

- [x] Download the prebuilt `pluginval` binary (or build from source) — it's a standalone CLI tool,
  not a library to link against, so no CMake integration needed beyond knowing its path. Lives at
  `C:\Users\Projektor\JUCE\Projects\DevTools\pluginval.exe`, that folder added to the user PATH.
- [x] **Strictness level 5** (Tracktion's own docs describe this as thorough but unlikely to produce
  false positives — the level most projects run in CI, vs. maxing at 10 immediately) and
  **VST3 only** for now, matching what's actually built/tested elsewhere in this plan (the Standalone
  target has its own separate launch script and isn't a `pluginval` concern).
  Invocation: `pluginval --strictness-level 5 --validate "path/to/Addictive.vst3"`, non-zero exit
  code on failure — directly scriptable and agent-invokable.
- [x] Cheapest system to add of the four — no new test-fixture data, no new CMake target, just a
  wrapper script (`scripts/run_pluginval.py`) that builds the VST3 (reusing
  `build_release_vst3.py`'s existing build logic) and runs `pluginval` against it. **Verified
  end-to-end 2026-07-05**: `python scripts/run_pluginval.py` built `Addictive_VST3` (Release) and
  pluginval (strictness level 5) reported "all checks passed."

---

## 8. `Addictive_Tests.exe` — one binary, subcommand-dispatched

Resolved this session: rather than three separate console-app CMake targets, all three JUCE-side
systems share **one binary**, matching `git`'s own subcommand shape — one CMake target, and all
three systems already need the same headless JUCE bootstrapping
(`ScopedJuceInitialiser_GUI`, linking `Addictive`), so there's no real isolation benefit to
separate binaries.

Deliberately usable two ways: invoked directly at the terminal by a developer (for manual,
interactive debugging/authoring of a test), and invoked by the Python wrapper scripts (§9), which
just capture the same stdout/exit code — no separate machine-readable protocol. This also means the
testing tool itself gets exercised/"tested" through ordinary direct use, not only through the
automated wrapper path.

```
Addictive_Tests.exe unittest [--filter <name>]
Addictive_Tests.exe nulltest <test-case.json> [--index <n>] [--details]
Addictive_Tests.exe nulltest --all                              (matrix: all presets x all settings)
Addictive_Tests.exe screenshot [--key <ConfigKeys::XxxType>] [--state idle|hover|select] [--details]
Addictive_Tests.exe screenshot --all
Addictive_Tests.exe screenshot --approve <key>                  (promotes a NEW/reviewed render to baseline)
Addictive_Tests.exe --help / <subcommand> --help
```

- [ ] `src/Tests/Main.cpp` — entry point, parses the subcommand, dispatches to
  `UnitTestRunner`/`NullTestRunner`/`ScreenshotTestRunner`.
- [ ] Every subcommand prints human-readable pass/fail directly to stdout and returns a real exit
  code (0 = all passed, nonzero = at least one failure) — the entire "protocol."
- [ ] **On a multi-test run with failures**, output names each failing test as `<file>: #<index>
  "<name>"` — the index is that test's position within its own file's `tests` array (not global
  across an `--all` run), so the printed line doubles as a directly reusable, reproducible selector
  (`nulltest <file> --index <n>`) independent of anything else in the batch.
- [ ] `--details` gates the expensive/verbose extras specifically: the null-test system's 10
  worst-scoring windows, and the screenshot system's third diff-overlay image. Works on both single
  targeted runs and multi-test/`--all` runs.

---

## 9. The agent-integration layer (shared)

One pattern, reused three times (`pluginval`'s wrapper is simpler — see §7) — same shape as
`scripts/check_warnings.py`, **with one deliberate departure from that script's original
behavior**, settled this session and retrofitted into `check_warnings.py` itself too: skip the
Claude call entirely on an all-clean run.

1. A Python wrapper script runs `Addictive_Tests.exe <subcommand>` (or `pluginval`) and captures its
   raw stdout and exit code. `run_unit_tests.py`/`run_null_tests.py`/`run_screenshot_tests.py` each
   build `Addictive_Tests` in **Debug** first (these three test logic/rendering correctness, not
   release-mode performance, so Debug is fine and faster to iterate on) — mirroring the role
   `build_release_vst3.py` already plays for `run_pluginval.py`'s **Release** build (§7), which
   stays Release since pluginval is specifically validating the artifact that actually ships. The
   built exe always lands at the same fixed path, `tests/bin/Addictive_Tests.exe` (§10), regardless
   of which build directory compiled it.
2. **If the exit code indicates success, stop here** — print a short "all passed" line and exit 0.
   No Claude call, no report file. (`check_warnings.py` was updated this session to match: it now
   exits immediately with "No warnings found. Nothing to fix -- skipping Claude review." instead of
   always invoking Claude — these wrapper scripts are expected to run far more often, per test
   iteration, than the occasional clang-tidy pass, so the cost of an unconditional call is felt much
   more here.)
3. Only on failure: build a prompt embedding the raw output (for screenshot failures with
   `--details`, this includes instructing Claude to `Read` the baseline/new-render/diff-overlay
   image paths directly, not just a percentage) plus task-specific judgment instructions, and call
   `claude --print --allowedTools Write` (passed via stdin, not argv — the same Windows
   command-line-length lesson `check_warnings.py` already hit).
4. Claude triages the results and writes a dated report to `docs/test-results/` (sibling to
   `docs/clang tidy check/`, not reusing that folder since it's a different report category), e.g.
   `docs/test-results/2026-07-10_null-test-results.md`.
5. The wrapper script's own exit code still reflects whether the *raw* tool found failures — usable
   standalone (CI, or manual use without invoking Claude at all); the Claude step is a triage/summary
   layer on top, not a replacement for the real pass/fail signal.

- [ ] One wrapper script per system: `scripts/run_unit_tests.py`, `scripts/run_null_tests.py`,
  `scripts/run_screenshot_tests.py`, `scripts/run_pluginval.py`.
- [ ] The three JUCE-side wrapper scripts each build `Addictive_Tests` (Debug config) before
  invoking it, then run the fixed `tests/bin/Addictive_Tests.exe` path (§10).
- [ ] Consider a thin `scripts/run_all_tests.py` later that calls all four in sequence and produces
  one combined summary report, once all four individually exist and are stable — not a day-one
  requirement.

---

## 10. Build-system prerequisite: reusing `Addictive` as the shared core + entry-point split

Three of the four systems need to run plugin logic **headlessly**, without the actual VST3 plugin-
format wrapper `juce_add_plugin` generates. Today `CMakeLists.txt` globs everything under `src/`
into one `Addictive` plugin target — there's no separate way to link `Core`/`Generators`/`Graphics`
logic into a different, non-plugin executable.

**Resolved this session, then corrected during implementation (2026-07-05)**: the original sketch
here called for a brand-new `AddictiveCore` static-library target, built with a plain `add_library`,
that both `Addictive` and a new `Addictive_Tests` console app would link. That turned out to be
technically unworkable: `juce_generate_juce_header(<target>)` — required for every source file's
`#include <JuceHeader.h>` to resolve — hard-errors unless `<target>` was created by
`juce_add_plugin`/`juce_add_console_app`/`juce_add_gui_app` (confirmed by reading
`JUCEUtils.cmake:562-567`; a plain `add_library` target never gets the `JUCE_GENERATED_SOURCES_DIRECTORY`
property that function requires). Trying to have `AddictiveCore` reuse `Addictive`'s generated header
instead doesn't work either — it needs an `add_dependencies(AddictiveCore Addictive)` build-order edge,
which forms a cycle with `Addictive` already linking `AddictiveCore` for its own compilation.

**The fix: no separate `AddictiveCore` target at all.** `juce_add_plugin(Addictive ...)` already
produces exactly the "shared code" static library the original sketch wanted — it's just already
named `Addictive`. `Addictive_Tests` links directly against that existing target instead of a new
intermediate one:

- `Addictive`'s module linkage (`juce::juce_audio_basics`, `juce_dsp`, etc., **and** `BinaryData` —
  in the `target_link_libraries(Addictive ...)` blocks) changes from `PRIVATE` to `PUBLIC`.
  **Sharpened after the first compile attempt caught a gap**: `juce_add_plugin` already re-exports
  its own effective compile *definitions* as an `INTERFACE` property regardless of a dependency's
  visibility — so `JUCE_TARGET_HAS_BINARY_DATA=1` reached `Addictive_Tests` even while `BinaryData`
  was still `PRIVATE`. But there's no equivalent re-export for *include directories*: `Addictive_Tests`
  still couldn't find the generated `BinaryData.h` itself, failing with "Cannot open include file"
  despite the `#if JUCE_TARGET_HAS_BINARY_DATA` guard around the `#include` correctly evaluating
  true. `BinaryData` needed the same `PRIVATE`→`PUBLIC` flip as the plain JUCE modules for its
  include directory to actually reach `Addictive_Tests`. (`PRIVATE` vs. `PUBLIC` makes no difference
  to the actual VST3/Standalone link step either way, since CMake always forwards a static library's
  link dependencies transitively regardless of visibility — only compilation of a second target
  that links `Addictive` directly is affected.)
- `createPluginFilter()` (moved to `PluginEntry.cpp`, see below) ends up compiled into
  `Addictive_Tests.exe` too, since it links the whole `Addictive` static lib — but harmlessly
  unused: nothing else in `Addictive_Tests` defines it, and it never links a plugin-client format
  module (`juce_audio_plugin_client_VST3` etc.) that would call it. This is dead code, not a link
  conflict; the original plan's "must exist exactly once, can't be linked into the test console app"
  framing turned out not to be a real technical requirement, just an unnecessary purity goal once
  the `AddictiveCore` split proved unworkable.
- `src/Tests/**` (all of it — `Main.cpp`, `UnitTests/`, `NullTestRunner`, `ScreenshotTestRunner`)
  must be **explicitly excluded** from `Addictive`'s own source glob. This wasn't a concern before
  because `src/Tests/` didn't exist yet; now that it will, the existing `file(GLOB_RECURSE ...
  src/*.cpp)` in `CMakeLists.txt` would otherwise compile all the test-runner code straight into the
  shipping VST3/Standalone binary.

Separately, `PluginProcessor.cpp:10` directly `#include`s `PluginEditor.h` for `createEditor()` — so
`PluginProcessor` and `PluginEditor` are already coupled, meaning excluding *both* from the shared
library (as originally sketched) would need an extra refactor to decouple them. Decided: keep that
refactor minimal — both stay in `Addictive`, unchanged.

- [x] Extract `createPluginFilter()` into its own new file, `src/PluginEntry.cpp` — a few lines:
  `return new AddictiveAudioProcessor();`. Purely organizational (see above — it ends up compiled
  into `Addictive_Tests.exe` too, harmlessly unused) but still worth doing for clarity: a reader
  immediately sees this file's only job is the plugin entry point.
- [x] `CMakeLists.txt`'s source glob for `Addictive` excludes `src/Tests/**`.
- [x] `Addictive`'s module linkage (JUCE modules **and** `BinaryData`) switches from `PRIVATE` to
  `PUBLIC` — see the corrected explanation above; the `BinaryData` half of this was missed on the
  first pass and only caught once §4 actually tried to compile `Addictive_Tests`.
- [x] New `Addictive_Tests` console target (`juce_add_console_app`), sources auto-globbed from
  `src/Tests/*.cpp`/`*.h` (own glob, separate from `Addictive`'s — matches the "auto-globbed like
  every other `src/` folder" convention §4 relies on for `src/Tests/UnitTests/`), links `Addictive`
  `PRIVATE`, and calls its own `juce_generate_juce_header(Addictive_Tests)`.
- [x] `Addictive_Tests`'s `RUNTIME_OUTPUT_DIRECTORY` target property is set to
  `${CMAKE_SOURCE_DIR}/tests/bin` — an absolute, project-root-relative path, so the compiled exe
  always lands under `tests/` rather than mixed in with the plugin's own build output. **Corrected
  2026-07-05, during §6**: this is *not* a single fixed path in practice — both existing build dirs
  (`cmake-build-debug`, `cmake-build-debug-visual-studio`) turned out to be the multi-config Visual
  Studio 17 2022 generator (confirmed via `CMakeCache.txt`, contrary to `CLAUDE.md`'s prior
  description of `cmake-build-debug` as Ninja — now fixed there too), and multi-config generators
  append a `/$<CONFIG>/` subfolder to `RUNTIME_OUTPUT_DIRECTORY` automatically unless a per-config
  override or generator expression is used. The exe from §4's build actually landed at
  `tests/bin/Debug/Addictive_Tests.exe`, not the flat `tests/bin/Addictive_Tests.exe` originally
  assumed here (see `docs/lessons.md`, 2026-07-05 entry). Wrapper scripts (§9) must search both the
  flat path and a `<Config>` subfolder rather than assuming one fixed location. `tests/bin/` is
  gitignored.

---

## 11. Suggested build order

Resolved this session — required systems first, then the actual testing systems built on top of
them:

1. [x] §10's CMake split (`PluginEntry.cpp` + `Addictive_Tests` console target linking `Addictive`
   directly) — everything else depends on this existing.
2. [x] §2 — the Serializer (`PresetSerializer`, both container flavors, plus the real
   `getStateInformation`/`setStateInformation` implementation).
3. [x] §3 — `UserSettingsManager`.
4. [x] §4 — System 1 (JUCE `UnitTest`) — proves the console-app target and subcommand dispatch work
   at all, and immediately has real, non-trivial things to test (the Serializer's round-trip,
   `UserSettingsManager`'s load/default behavior) rather than starting on thin ground.
5. [x] §7 — System 4 (`pluginval`) — nearly free once `build_release_vst3.py` already works; do it
   early for the value/effort ratio even though it's not blocking anything else.
6. [x] §6 — System 3 (UI screenshots) — no blocking dependency on anything above besides the CMake
   split, and directly useful for the *next* sprint after this one (the console/command system, §12)
   which touches a lot of new UI.
7. [x] §5 — System 2 (Null Testing) — last, since it's the only one that actually depends on both
   the Serializer and `UserSettingsManager` existing.

---

## 12. What comes after this

**Next big feature sprint after this testing system: the console & command window system**
(`plugin-vision.md` §10, §16 priority 1 — logging + command window, top of the dev priority
stack). Noting it here now so it isn't lost: once the testing system above exists, the console/
command system should get test coverage baked in from the start (unit tests for the command
parser, screenshot baselines for the new `TerminalTextDisplay`/`TypableTextField`/`MenuFolder`
components from `TODO.txt`) rather than retrofitted after the fact the way this plan is doing for
the existing UI.

---

## Known issues

Flagged during this grilling session:

- ~~`plugin-vision.md` §8/§11 described presets as JSON~~ — **resolved 2026-07-05**: updated to
  reflect this plan's XML decision (§2). Skins/commands staying JSON while presets use XML is
  confirmed as two deliberate answers, not an inconsistency — §9/§10 need no changes. If a
  JSON-based preset format is ever wanted later after all, `PresetSerializer` (§2) already
  encapsulates the format behind its own interface, so adding a third read/write pair is additive,
  not a rearchitecture.
- ~~`CLAUDE.md` still needs a new workflow line~~ — **resolved 2026-07-05**: added, now that
  `scripts/run_screenshot_tests.py` exists.
- **Hover/select screenshot states are deferred, not built.** `ScreenshotTestRunner` only ever
  renders the idle state — when the console/command system (§12) exists and can drive a
  component's real config/state through it, come back and add hover/select capture (and the
  `--state idle|hover|select` CLI flag §8 originally sketched) rather than adding test-only
  setters to the 4 components that self-track `hovering`/`pressed`
  (`ButtonTextComponent`/`ButtonIconComponent`/`MenuItemComponent`/`MenuDropdownComponent`).
- **`Cordic::cos()` has a real sign bug in quadrants II and IV**, caught by `CordicTests.cpp` (§4)
  on its first real run — 14/64 test points failed, all sign-flipped (matching magnitude, opposite
  sign), all at angles in `(pi/2, pi)` or `(3pi/2, 2pi)`. Root cause: `reduceAngleForCordic`'s
  `sign` field is derived from **sine's** per-quadrant sign (positive in QI/QII, negative in
  QIII/QIV) and applied identically to both `Cordic::sin()` and `Cordic::cos()` — correct for `sin`
  in all four quadrants, and correct for `cos` in QI/QIII (where `cos`'s sign happens to coincide
  with `sin`'s), but **wrong for `cos` in QII/QIV** (`cos` is negative in QII and positive in QIV —
  the opposite of `sin`'s sign there). `Cordic::cos()` needs its own quadrant-sign derivation, not
  the shared one `reduceAngleForCordic` currently returns. Not fixed here — flagged per instruction
  to avoid derailing the testing-system plan itself; pick up as its own small fix next.
- **`OvertoneEngine`'s default-preset output regularly exceeds +/-1.0** — caught while calibrating
  §5's first null-test baselines (2026-07-05): the default preset's raw float render peaks around
  `1.23` (summing 512 harmonics, each at `ParameterConfigs::harmonicVolumeDefault`, easily clears
  full scale). This is a DSP gain-staging matter (the engine itself, or a future limiter/normalize
  stage), not a testing-harness bug — the harness itself was fixed to store baselines as 32-bit
  float WAV specifically so it stops silently clipping this against its will (see Status). Not
  fixed here, same "found via the new test system, deliberately not fixed here" precedent as the
  `Cordic::cos()` bug above; pick up as its own task next.
- **`--all` null-test matrix mode is deliberately not built.** Its note/duration/sampleRate
  defaults and baseline-naming scheme (`tests/audio/baselines/<preset>_<settings>.wav`?) were never
  pinned down when this plan was originally grilled. Explicit test-case files (like
  `tests/audio/overtone_tests.json`, built for §5) are the real first deliverable per
  `plugin-vision.md` §18; come back to `--all` once there's an actual second/third explicit test
  case file to justify the bulk-sweep mode, and pin down its defaults with the user then.
- **§9 (the shared Claude-triage/agent-integration layer) is not built for any of the three
  JUCE-side wrapper scripts yet.** `run_pluginval.py`, `run_screenshot_tests.py`, and
  `run_null_tests.py` are all raw-wrapper-tier only (build, run, print, exit with the tool's own
  exit code) — none of them call `claude --print` to triage a failure the way `check_warnings.py`
  does. All four systems named in TODO.txt now exist in some form; whether to keep building §9 (and
  `run_unit_tests.py`, the one wrapper script still missing) under this same plan, or consider the
  plan itself finished and move it to `docs_old/plans/` per `CLAUDE.md`'s lifecycle rules, is an
  open question for the user — not decided here.
