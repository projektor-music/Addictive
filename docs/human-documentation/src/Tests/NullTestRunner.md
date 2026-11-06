# NullTestRunner

## Related docs
- Module doc: [`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md). Dispatched from: [`docs/human-documentation/src/Tests/Main.md`](docs/human-documentation/src/Tests/Main.md). Sibling regression system: [`docs/human-documentation/src/Tests/ScreenshotTestRunner.md`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §15 "Null Testing System" — the only one of the four systems the vision doc specifies, and §21 "Demo Scope" for the two-test-case deliverable.
- What it loads and renders through: [`docs/human-documentation/src/Core/Serialization/PresetSerializer.md`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md), [`docs/human-documentation/src/Core/Managers/UserSettingsManager.md`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md), [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).

## Role
Renders audio headlessly through a real processor from a JSON test-case file and diffs each render against a baseline WAV.

## Design reasoning

**"Null testing" is the audio-engineering meaning: render twice, subtract, and expect silence.** The
assertion is that the difference between a fresh render and an approved baseline is zero — which is why the
headline number is an **RMS difference** rather than a boolean. It makes the test both strict (any change
shows) and informative (how much, and where).

**It renders through a real, freshly-constructed `AddictiveAudioProcessor` and never touches the GUI.**
Each case gets its own processor instance, so no state leaks between cases and nothing depends on editor
existence. Same discipline as [`ScreenshotTestRunner`](docs/human-documentation/src/Tests/ScreenshotTestRunner.md), from the opposite direction.

**Test cases are data, not code.** A JSON file lists cases with a preset path, a settings path, a MIDI note,
a duration, a sample rate, a diff window size, and a baseline path. Adding coverage is authoring a file, not
recompiling — which is what lets the suite grow with sound design rather than with development.

**A case names both a preset *and* a settings file, and that separation is deliberate.** Preset content and
user-scoped preferences are different things
([`PresetSerializer`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md) versus
[`UserSettingsManager`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md)), and the archetypal null-test case —
"the same sound at 1× versus 8× oversampling" — varies only the second. Folding them into one file would
make that case inexpressible.

**Plain-text XML presets exist for exactly this.** Fixtures are hand-authorable and git-diffable, so a
failing case can be inspected and a preset hand-edited. That is the whole reason
[`PresetSerializer`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md) carries a second container format.

**Two diagnostic layers, and the second is opt-in.** The RMS figure says *whether* the render changed;
`worstWindows()` says *where*, returning the ten highest-peak-difference windows. Under `--details` that
turns "RMS diff 0.0003" into a list of sample offsets — the difference between knowing a regression exists
and knowing whether it is a click at note-on or a slow drift across the tail. Window size defaults to
`"auto"`, meaning the 512-sample render block.

**Three outcomes, and `New` is not a pass** — identical to the screenshot runner. A first capture must be
approved by a human before it becomes a baseline.

**A load or render failure is a distinct result, not an exception.** `Result::error` carries the message
(a bad preset or settings path) and the case reports `FAIL` with that text, so one broken path does not
abort the batch.

**`writeDefaultPreset()` is a bootstrap tool and is explicitly not part of the pass/fail surface.** It
constructs a processor at default parameters and writes its state as plain-text XML, giving a
starting-point fixture to hand-edit. It solves the chicken-and-egg problem every fixture-based system has
on day one: authoring the first preset by hand means writing 1029 parameter entries.

**The fixture's transport is re-asserted every block with the position moved on.** A real host reports a
bar position that advances with the render, so a runner that latched one position before the first block
rendered every transport-locked modulator standing still — the fixture then proved only that a frozen
phase is reproducible. The position is carried in a local and advanced by each block's own length, which
keeps it exact at any block size rather than accumulating a per-block rounding. The rejected alternative —
a fixture naming a position per block — would have made every case restate arithmetic the runner already
knows how to do.

## History & evolution

**Created 2026-07-05**, alongside the other harness files. It is the one testing system that
[`docs/plugin-vision.md`](docs/plugin-vision.md) specified in advance (§15); the design session
resolved its concrete shape — the test-case format, the preset/settings split, and the diff strategy.

**Two of its dependencies were designed in the same session, and in this order because of it.**
[`PresetSerializer`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md) and
[`UserSettingsManager`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md) both had open questions that had to be
settled before a test case could name a preset and a settings file at all. **This runner is why
[`PresetSerializer`](docs/human-documentation/src/Core/Serialization/PresetSerializer.md) has a plain-text flavour** — and, less happily, the null-testing work is also where
preset serialization **diverged from the 2025 human-readable-domain-value contract**, adopting the standard
JUCE normalized-APVTS path "to make everything easier." That divergence was **ruled an accepted trade-off on
2026-08-19** rather than a defect, so this system's convenience is the direct cause of a *settled* design
decision rather than of a standing open question; see that file's History.

**`--all` matrix mode was specified and never built.** Every preset × every settings file, with a
generated baseline naming scheme — dropped because its note/duration/sampleRate defaults and that naming
scheme were never pinned down. Explicit test-case files were the real deliverable
([`docs/plugin-vision.md`](docs/plugin-vision.md) §21 asks for "a batch runner against at least two test
cases for the `OvertoneGenerator`"). The header records this as a deliberate deferral rather than an
oversight.

**It has been the acceptance gate for every audio-affecting change since.** Commit messages through the
resizes and pitch-modulation work report it explicitly — "both null tests at 0.000000 RMS diff" — which is
what allowed a series of layout and engine refactors to be landed with confidence that the sound was
untouched.

**Its own coverage is thin, and deliberately so for now:** two cases against one generator. Per
[`docs/human-documentation/src/Tests/_module.md`](docs/human-documentation/src/Tests/_module.md)'s classification this system is a good TDD candidate — an audio contract is
often specifiable in advance — but no null test has yet been written before the behaviour it tests.

## Open questions / friction with Plugin-vision

- **Coverage is two cases and one oscillator.** Every future generator type, the mixer matrix, and the
  effects patcher will each need their own; nothing tracks that gap.
- **`--all` remains unbuilt**, and the reason it stalled — undecided defaults and baseline naming — is still
  undecided.
- **A tolerance question is deferred, not answered.** Every current comparison is exactly `0.000000`, so
  nothing has forced a decision about what RMS difference is acceptable. It will be forced by the first
  legitimately non-deterministic feature (randomization per
  [`docs/plugin-vision.md`](docs/plugin-vision.md) §11, or anything voice-order-dependent), and by
  cross-machine floating-point differences if this ever runs anywhere but one developer's desktop.
- **Baselines are WAVs in the repository.** Fine at this size; a growing suite of longer renders makes
  repository weight a real consideration, and there is no policy on it.
- **Oversampling is the motivating case but additive is exempt from it.** §18 exempts additive synthesis
  from oversampling (partials are computed directly), so the archetypal "1× versus 8×" case does not
  currently exercise a difference for the only generator that exists.
- **The test-case JSON has no schema and no version field**, so a malformed or outdated case surfaces as a
  render error rather than as a clear diagnostic.

## Reference

Every member of `NullTestRunner`, one line each, grouped by role.

**Public types**
- `enum class Outcome { Pass, Fail, New }`
- `struct WindowDiff` — `windowIndex`, `peakDifference`.
- `struct Result` — `name`, `index`, `outcome`, `rms` (meaningful only for `Pass`/`Fail`), `worstWindows` and
  `newRenderFile` (details runs only), and `error` (non-empty if the case failed to load or render).

**Public interface**
- `std::vector<Result> run(const juce::File& testCaseFile, int onlyIndex = -1, bool writeDetails = false)` —
  runs every case in the file's `tests` array, or just one by index. `writeDetails` additionally writes the
  render to `tests/audio/` and computes the ten worst windows for any case with a baseline.
- `bool approve(const juce::File& testCaseFile, int index)` — re-renders one case and overwrites its baseline
  WAV, creating folder and file on a first capture.
- `static bool writeDefaultPreset(const juce::File& destination)` — fixture-authoring helper: a fresh
  processor at default parameters, saved as plain-text XML. **Not part of the pass/fail CLI surface.**

**Private test-case model**
- `struct TestCase` — `name`, `preset`, `settings`, `note` (default 60), `duration` (1.0),
  `sampleRate` (44100.0), `diffWindowSize` (0 meaning auto, i.e. the render block size), `baseline`.
- `static constexpr int renderBlockSize = 512`
- `static std::vector<TestCase> loadTestCases(const juce::File&)`

**Private rendering and I/O**
- `static juce::AudioBuffer<float> render(const TestCase&)` — constructs a fresh processor, applies preset
  and settings, plays the note for the duration, and returns the buffer.
- `static juce::AudioBuffer<float> loadWav(const juce::File&, double& outSampleRate)` /
  `static bool writeWav(const juce::AudioBuffer<float>&, double, const juce::File&)`

**Private comparison**
- `static double rmsDifference(const juce::AudioBuffer<float>&, const juce::AudioBuffer<float>&)` — the
  headline verdict number.
- `static std::vector<WindowDiff> worstWindows(const juce::AudioBuffer<float>&, const juce::AudioBuffer<float>&, int windowSize)` —
  the ten highest-peak-difference windows, for locating a regression in time.
- `Result diffCase(const TestCase&, int index, bool writeDetails) const`

## Source files

**Documents this file:**
- [`src/Tests/NullTestRunner.h`](src/Tests/NullTestRunner.h)
- [`src/Tests/NullTestRunner.cpp`](src/Tests/NullTestRunner.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Serialization/PresetSerializer.h`](src/Core/Serialization/PresetSerializer.h)
- [`src/Core/Serialization/PresetSerializer.cpp`](src/Core/Serialization/PresetSerializer.cpp)
- [`src/Tests/ScreenshotTestRunner.h`](src/Tests/ScreenshotTestRunner.h)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)
- [`src/Core/Managers/UserSettingsManager.h`](src/Core/Managers/UserSettingsManager.h)
- [`src/Core/Managers/UserSettingsManager.cpp`](src/Core/Managers/UserSettingsManager.cpp)

As of 2026-10-06 its processor setup lives in `RenderFixture`, shared with the benchmark.

A case may space its notes by `noteIntervalMs`, placing each note on and off at its own sample whatever the block size, so a sequenced patch renders the same on any host block.
