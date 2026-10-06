# Release benchmark

A report-only CPU benchmark of the audio engine, built in Release, reusing the null-test fixtures.

## Status

- **Last completed:** chapter 4 — plan FINISHED 2026-10-06.
- **Next:** nothing; awaiting manual archiving.
- **Drift:** none; validated against the code on 2026-10-06.
- **Null tests before chapter 1:** overtone #0–#6 PASS at RMS 0.000000; aliasing #0 FAIL at RMS 0.552892 (needs a hand-flipped flag); modulation #0 and #2 NEW, #1 and #3 PASS at RMS 0.000000.

## Settled decisions

- Only a benchmark is built; the engine SIMD work is deferred (`docs/deferred.md`) because all three lags were Debug-only.
- Report-only: it never fails on a slowdown, because desktop timing noise makes a threshold cry wolf and there is no CI.
- The developer runs it whenever audio-related code changes.

## Files to be touched

| File | Change |
|---|---|
| `src/Tests/RenderFixture.h` / `.cpp` | New: the processor setup shared by both audio harnesses. |
| `src/Tests/NullTestRunner.cpp` | `render()` calls `RenderFixture::prepare()` instead of its inline setup. |
| `src/Tests/BenchmarkRunner.h` / `.cpp` | New: loads bench cases, times `processBlock`, reads and writes the baseline. |
| `src/Tests/Main.cpp` | New `bench` subcommand, usage text, `main()` comment. |
| `src/Tests/AllocationCounter.h` | One stale sentence about the build config. |
| `tests/audio/bench_cases.json` | New: the five bench cases. |
| `tests/presets/bench_overtone.xml` | New: default state with a voice count of 32. |
| `tests/audio/bench_baseline.json` | New: the first recorded numbers. |
| `scripts/build_release_tests.py` | New: Release twin of `build_debug_tests.py`. |
| `scripts/run_benchmark.py` | New: the wrapper. |
| `.gitignore` | Ignores `/Addictive_Tests Release/`. |
| `CLAUDE.md` | Scripts table and the list of directly runnable wrappers. |
| `docs/conventions.md`, `docs/structure.md`, `docs/glossary.md` | See chapter 4. |
| `docs/human-documentation/src/Tests/` | Two new docs, two one-line appends. |

---

## Chapter 1 — Shared render fixture

The benchmark must load a fixture exactly the way the null tests do, so that setup moves into one function.

Not unit-testable: it is a behaviour-preserving move, verified by the null tests themselves.

### Declaration — `src/Tests/RenderFixture.h`

```cpp
#pragma once

#include <JuceHeader.h>

class AddictiveAudioProcessor;

namespace RenderFixture
{
    /**
        Loads a fixture into a freshly constructed processor and prepares it to render.

        Domain state is applied before parameters, mirroring the processor's own load order; a preset
        that fails to parse leaves every value at its default. Loads `settings` through the global
        UserSettingsManager, so it mutates process-wide state. The transport is latched before
        prepareToPlay(), because that call resets what a free-running phase is measured from.
    */
    void prepare(AddictiveAudioProcessor& processor,
                 const juce::File& preset,
                 const juce::File& settings,
                 double bpm,
                 double ppqPosition,
                 bool playing,
                 double sampleRate,
                 int blockSize);
}
```

### Checkboxes

- [x] Run `python scripts/run_null_tests.py` on `tests/audio/overtone_tests.json`, `overtone_aliasing_tests.json` and `modulation_tests.json`, and write each case's outcome and RMS into this Status.
- [x] Create the pair with `python scripts/new_file.py --name RenderFixture --type cpp --dest src/Tests`, then replace the header body with the declaration above.
- [x] Implement `prepare()` in `RenderFixture.cpp` by moving `NullTestRunner.cpp` lines 98–125 (from `auto& apvts` through `prepareToPlay`) into it, with their `//` comments.
- [x] `RenderFixture.cpp` includes `"RenderFixture.h"`, `"PluginProcessor.h"`, `"Core/Serialization/PresetSerializer.h"` and `"Core/Managers/UserSettingsManager.h"`.
- [x] In `NullTestRunner::render()`, replace the moved lines with `RenderFixture::prepare(processor, testCase.preset, testCase.settings, testCase.bpm, testCase.ppqPosition, testCase.playing, testCase.sampleRate, renderBlockSize);` and keep a local `double ppqPosition = testCase.ppqPosition;` for the per-block loop.
- [x] Drop any include from `NullTestRunner.cpp` that nothing there uses any more.
- [x] Re-run the three null-test files; every outcome and RMS must match the ones recorded in Status.
- [x] Commit `refactor(tests): share fixture setup between audio harnesses`.

---

## Chapter 2 — Benchmark runner and `bench` subcommand

This chapter times `processBlock` alone over a fixed note schedule and reports CPU as a percentage of real time.

Not unit-testable: a timing has no implementation-independent right answer (testing rule 1).

### Declaration — `src/Tests/BenchmarkRunner.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include <map>
#include <vector>

/**
    Headless CPU benchmark: renders bench cases through a real processor and times processBlock().

    Report-only by design; nothing here passes or fails on speed. Its numbers mean something only in a
    Release build, which is why scripts/run_benchmark.py builds Release.
*/
class BenchmarkRunner
{
public:
    /** One case's timing. Read `error` first: when it is set, nothing else is meaningful. */
    struct Result
    {
        // The case's "name" field, and the key the baseline is matched on.
        juce::String name;

        // Position within the case file's "tests" array, which is what --index takes.
        int index = 0;

        // The voice limit the processor held after loading, so a preset that silently failed to load reads as 8, not 32.
        int voiceLimit = 0;

        // Median over repetitions of total processBlock() time divided by audio duration, times 100.
        double cpuPercent = 0.0;

        // Median over repetitions of each repetition's slowest block divided by that block's duration, times 100.
        double worstBlockPercent = 0.0;

        // Non-empty only when the case could not be run: a missing preset or settings file.
        juce::String error;
    };

    /**
        Times every case in the file, or only the one at `onlyIndex` when that is >= 0.

        Each case renders once untimed, then `repetitions` timed renders, each on a freshly
        constructed processor. `repetitions` below 1 is treated as 1.
    */
    std::vector<Result> run(const juce::File& caseFile, int onlyIndex, int repetitions);

    /** Writes `results` (skipping errored ones) as the baseline JSON, creating the parent folder. Returns whether the write succeeded. */
    static bool writeBaseline(const juce::File& destination, const std::vector<Result>& results, int repetitions);

    /** Reads a baseline keyed by case name, with only `cpuPercent` and `worstBlockPercent` filled. Empty for a missing or unparseable file. */
    static std::map<juce::String, Result> loadBaseline(const juce::File& file);

private:
    /** One note-on or note-off at an absolute sample position within the render. */
    struct ScheduledEvent
    {
        int sample = 0;
        int note = 60;
        bool isNoteOn = true;
    };

    /** One case as parsed from the JSON; every field except the files has a default. */
    struct BenchCase
    {
        juce::String name;
        juce::File preset;
        juce::File settings;

        // MIDI notes, started in array order.
        std::vector<int> notes;

        // Milliseconds between consecutive note-ons; 0 starts every note at sample zero.
        double noteIntervalMs = 0.0;

        // Milliseconds each note is held; 0 holds it to the end of the render.
        double noteLengthMs = 0.0;

        // Seconds of audio per repetition.
        double duration = 4.0;

        double sampleRate = 44100.0;
    };

    /** One timed repetition's two figures, before the median is taken. */
    struct Timing
    {
        double cpuPercent = 0.0;
        double worstBlockPercent = 0.0;
        int voiceLimit = 0;
    };

    static constexpr int renderBlockSize = 512;

    /** Parses the file's "tests" array. Empty for a missing or unparseable file. */
    static std::vector<BenchCase> loadCases(const juce::File& file);

    /** Expands a case's notes into events sorted by sample, note-offs before note-ons at the same sample, dropping any past the render's end. */
    static std::vector<ScheduledEvent> schedule(const BenchCase& benchCase);

    /** Constructs a processor, loads the case through RenderFixture::prepare(), and times one full render. */
    static Timing timeRender(const BenchCase& benchCase);

    /** Middle value of `values`, or the mean of the two middle values for an even count; 0 when empty. */
    static double median(std::vector<double> values);
};
```

### Render loop — `timeRender()`

Only the `processBlock()` call sits inside the timed region; building MIDI and re-latching the transport stay outside it.

```cpp
const auto start = juce::Time::getHighResolutionTicks();
processor.processBlock(block, midi);
const double seconds = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - start);

totalSeconds += seconds;
worst = std::max(worst, seconds / ((double) thisBlock / benchCase.sampleRate));
```

- The processor is set up with `RenderFixture::prepare(processor, preset, settings, 120.0, 0.0, true, sampleRate, renderBlockSize)`.
- `voiceLimit` reads `(int) processor.getDomainStateRegistry().get(registry.resolve(DomainStateConfigs::voiceCountID), 0)` after `prepare()`.
- Each block takes the events whose `sample` falls in `[written, written + thisBlock)`, at offset `sample - written`, with velocity 100 on channel 1.
- The transport is re-asserted every block with a moving ppq, exactly as `NullTestRunner::render()` does.
- `cpuPercent = totalSeconds / (totalSamples / sampleRate) * 100`, and `worstBlockPercent = worst * 100`.

### `bench` subcommand — `src/Tests/Main.cpp`

```
Addictive_Tests bench <cases.json> [--index <n>] [--repetitions <n>] [--compare <baseline.json>] [--record <baseline.json>]
```

- `--repetitions` defaults to 5.
- The first output line is `Benchmark: <n> repetitions, <juce::SystemStats::getCpuModel()>`.
- Under `#if JUCE_DEBUG` it then prints `WARNING: Debug build -- these numbers do not describe the shipped plugin.`
- Each case prints `#<i> "<name>"  voices <v>  CPU <x.xx>%  worst block <y.yy>%`.
- With `--compare`, each case appends `  (baseline <x.xx>%, <+/-z.z>%)`, or `  (no baseline)` when the name is absent.
- With `--record`, the baseline is written after printing, so a run can compare and record at once.
- An errored case prints `ERROR #<i> "<name>"  <error>`.
- The exit code is 1 only when the case file is missing, no case matches, or any case errored; it is never 1 for speed.

### Baseline format — `tests/audio/bench_baseline.json`

```json
{
  "recorded": "<juce::Time::getCurrentTime().toISO8601(true)>",
  "cpu": "<juce::SystemStats::getCpuModel()>",
  "repetitions": 5,
  "cases": [ { "name": "...", "cpuPercent": 3.21, "worstBlockPercent": 7.90 } ]
}
```

### Bench cases — `tests/audio/bench_cases.json`

| # | name | notes | interval / length | settings | duration |
|---|---|---|---|---|---|
| 0 | `1 voice, C2 held` | `[36]` | 0 / 0 | `default.json` | 4.0 |
| 1 | `8 voices, C2-C3 chord held` | `[36,38,40,41,43,45,47,48]` | 0 / 0 | `default.json` | 4.0 |
| 2 | `32 voices, C1-G3 chromatic held` | `24`..`55` | 0 / 0 | `default.json` | 4.0 |
| 3 | `32 voices, fast run of 64 notes` | `36`..`67` twice | 25 / 80 | `default.json` | 4.0 |
| 4 | `32 voices held, 8x oversampling` | `24`..`55` | 0 / 0 | `high_oversampling.json` | 2.0 |

Every case uses `tests/presets/bench_overtone.xml` at 44100 Hz; the file opens with a one-line `"_covers"` key like `modulation_tests.json`.

### Checkboxes

- [x] Create the pair with `python scripts/new_file.py --name BenchmarkRunner --type cpp --dest src/Tests` and write the declaration above.
- [x] Implement `loadCases()` on the `NullTestRunner::loadTestCases()` pattern, resolving paths against the working directory.
- [x] Implement `schedule()`, `median()`, `timeRender()` and `run()`; `run()` reports a missing preset or settings file as `error` without rendering.
- [x] Implement `writeBaseline()` and `loadBaseline()` with `juce::JSON` and `juce::DynamicObject`.
- [x] `BenchmarkRunner.cpp` includes `"BenchmarkRunner.h"`, `"RenderFixture.h"`, `"PluginProcessor.h"` and `"Core/Parameters/DomainStateConfigs.h"`, plus `<algorithm>`.
- [x] Add `int runBenchmark(const juce::StringArray& args)` to `Main.cpp`'s anonymous namespace, dispatch `"bench"` to it in `main()`, add its line to `printUsage()`, and change "one of three suites" to "one of four suites" in `main()`'s comment.
- [x] Author `tests/presets/bench_overtone.xml` with `python scripts/run_null_tests.py --write-default-preset tests/presets/bench_overtone.xml`, then set the `voice_count` entry's `value` to `32.0`, adding `<ENTRY id="voice_count" value="32.0"/>` inside `<DOMAINSTATE>` if the default write has none.
- [x] Write `tests/audio/bench_cases.json` from the table above.
- [x] Commit `feat(tests): bench subcommand times processBlock against bench cases`.

---

## Chapter 3 — Release build and wrapper

This chapter makes the numbers describe the shipped plugin, by building `Addictive_Tests` in Release behind its own wrapper.

Not testable: it is build plumbing, exercised by running it.

### `scripts/build_release_tests.py`

- Imports `PROJECT_ROOT` and `find_cmake` from `build_debug_tests`.
- `BUILD_DIR = PROJECT_ROOT / 'Addictive_Tests Release'`.
- `build() -> Path` always reconfigures with `-G 'Visual Studio 17 2022'`, then builds `--target Addictive_Tests --config Release`, exiting on failure exactly as `build_debug_tests.build()` does.
- `find_test_exe() -> Path` checks `tests/bin/Addictive_Tests.exe`, then `tests/bin/Release/Addictive_Tests.exe`, and exits naming `tests/bin` when neither exists.

### `scripts/run_benchmark.py`

```
python scripts/run_benchmark.py [--index N] [--repetitions N] [--compare] [--record]
```

- Fixed paths: `tests/audio/bench_cases.json` and `tests/audio/bench_baseline.json`.
- `--compare` and `--record` pass that baseline path to the exe's matching flag.
- Runs the exe with `cwd=PROJECT_ROOT` and exits with its exit code, like `run_null_tests.py`.

### Checkboxes

- [x] Write `scripts/build_release_tests.py` and `scripts/run_benchmark.py` as specified, each with a module docstring in the style of `run_null_tests.py`.
- [x] Add `/Addictive_Tests Release/` to `.gitignore` directly below `/Addictive_Tests Debug/`.
- [x] In `CLAUDE.md`, change "the four testing wrappers" to five by adding `run_benchmark.py`, and add table rows for `build_release_tests.py` and `run_benchmark.py`.
- [x] Run `python scripts/run_benchmark.py --repetitions 1`; it must build, print five case lines all showing `voices 32`, and print no Debug warning.
- [x] Commit `feat(scripts): Release-built benchmark wrapper`.

---

## Chapter 4 — First baseline and documentation

This chapter records the first numbers and leaves every doc describing the benchmark.

Not testable: documentation and a recorded measurement.

### Checkboxes

- [x] Run `python scripts/run_benchmark.py --record` and commit `tests/audio/bench_baseline.json`.
- [x] In `src/Tests/AllocationCounter.h`, change "Addictive_Tests builds Debug" to "the unit tests run in a Debug build".
- [x] In `docs/conventions.md` → Testing, change the "Assert on a countable property" bullet's "`Addictive_Tests` builds **Debug**" to "the unit tests build **Debug**", and append the sentence: "The one wall-clock figure is `run_benchmark.py`, which builds Release and only reports."
- [x] Append to `docs/conventions.md` → Testing: "**Run `python scripts/run_benchmark.py --compare` after any change to audio code (settled 2026-10-06)** — it reports and never fails, because desktop timing noise makes a threshold cry wolf and there is no CI."
- [x] Add `RenderFixture`, `BenchmarkRunner`, `bench_cases.json`, `bench_baseline.json`, `bench_overtone.xml` and the two scripts to `docs/structure.md`, one line each.
- [x] Add to `docs/glossary.md`: "**Bench case** — one entry in `tests/audio/bench_cases.json`: a preset, a note schedule and a duration, timed rather than diffed."
- [x] Write `docs/human-documentation/src/Tests/RenderFixture.md` and `BenchmarkRunner.md`; the latter records that it is report-only (rejected: a +25% gate, for timing noise and no CI) and Release-only (Debug lag proved fictional on 2026-10-06).
- [x] Append one line to `docs/human-documentation/src/Tests/NullTestRunner.md` and `Main.md` naming the shared fixture and the `bench` subcommand, without reading either file.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both must report zero findings.
- [x] Commit `docs: benchmark conventions, structure and glossary`.
