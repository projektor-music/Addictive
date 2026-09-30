# Console 1 of 4 — the log

The processor-side, per-instance log the command window will display, built to `plugin-vision.md` §14.1.

This is the first of a sequenced set of four written on 2026-09-30, implemented in order:
**1 logging** → 2 config reflection → 3 commands and skins → 4 console window.

## Status

- **Finished 2026-09-30.** Plan 2 is now the active plan.
- **Last completed:** chapter 2.
- **Next:** nothing; start plan 2.
- **Drift:** the mirrored doc lives under `docs/human-documentation/src/`, the audio FIFO is sized `audioQueueCapacity + 1`, and a private `append()` was added; all corrected below.
- **Decisions already taken, so nothing below is open:** per-instance logs with process-global entries
  copied into every live log; four levels; a ring buffer sized by a constant; audio-thread logging through
  a lock-free FIFO of a string-literal template plus up to two numbers; the log lives in the processor and
  survives the editor; `juce::Logger` output is routed into every live log.
- **Tests come first** in every chapter that has them (`conventions.md` → Testing, rule 5 as relaxed
  2026-09-30); this plan adds `LogHistoryTests.cpp`, the suite's 47th file.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Tests/UnitTests/LogHistoryTests.cpp` | 1 | New; the log's behaviour, written before the log. |
| `src/Core/Logging/LogHistory.h` / `.cpp` | 1 | New; `LogLevel`, `LogEntry`, `LogHistory`. |
| `src/Core/Util/Constants.h` | 1 | `logHistoryCapacity`. |
| `src/Tests/UnitTests/OvertoneEngineVoiceTests.cpp` | 2 | One case on the steal count, written first. |
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | 2 | `getStealCountThisBlock()`. |
| `src/PluginProcessor.h` / `.cpp` | 2 | Owns the log and the console's command history; logs six events. |
| `docs/structure.md` | 1 | `Core/Logging/`. |
| `docs/human-documentation/src/Core/Logging/LogHistory.md` | 1 | New mirrored doc. |
| `docs/glossary.md` | 1 | *Log history*. |

## 1. `LogHistory`

The one class every log line passes through, so the console, the audio thread and `juce::Logger` share one store.

### Declaration — `src/Core/Logging/LogHistory.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include "Core/Util/Constants.h"

#include <array>
#include <atomic>
#include <deque>
#include <vector>

/** How serious a log line is, in ascending order; the console shows a level and everything above it. */
enum class LogLevel
{
    Debug,
    Info,
    Warning,
    Error,
};

/** One line of the log. */
struct LogEntry
{
    juce::Time time;
    LogLevel level = LogLevel::Info;
    juce::String text;

    // Whether this line reports a config change, the one thing the terminal draws in its highlight colour.
    bool highlight = false;
};

/**
    One plugin instance's log: a bounded history of lines, fed from any thread.

    Owned by the processor, so it outlives every editor and a reopened console shows what was logged
    while it was closed.

    Every live instance registers itself in a process-wide list, which is how process-global code (the
    managers, ConfigFactory, juce::Logger) reaches every instance's log at once through broadcast().

    While at least one instance is alive, juce::Logger's current logger is a bridge that broadcasts every
    writeToLog() line at Info and still forwards it to the debugger; the bridge is installed only when no
    other logger is current, and removed with the last instance.
*/
class LogHistory  : private juce::Timer
{
public:
    /**
        @param capacity how many lines are kept; the oldest line is dropped when a new one would exceed it.
    */
    explicit LogHistory(int capacity = Constants::logHistoryCapacity);

    ~LogHistory() override;

    /**
        Appends one line, timestamped now.

        Any thread except the audio thread: it takes a lock and allocates.
    */
    void add(LogLevel level, const juce::String& text, bool highlight = false);

    /**
        Appends one line to every live LogHistory in the process.

        Same threading rule as add().
    */
    static void broadcast(LogLevel level, const juce::String& text, bool highlight = false);

    /**
        Queues one line from the audio thread, without locking or allocating.

        The line reaches the history when the message thread next drains the queue, timestamped with the
        moment it was queued. A full queue drops the line and counts it; the next drain reports the count
        as one Warning line.

        @param messageTemplate a string literal (it must outlive the drain), where "{0}" and "{1}" are
                               replaced by the two values; a value prints without decimals when it is a
                               whole number and with up to three otherwise.
    */
    void addFromAudioThread(LogLevel level, const char* messageTemplate,
                            double valueA = 0.0, double valueB = 0.0) noexcept;

    /** Moves every queued audio-thread line into the history. Message thread only; the timer calls it every drainIntervalMs. */
    void drainAudioEntries();

    /** A copy of every kept line, oldest first. */
    [[nodiscard]] std::vector<LogEntry> getEntries() const;

    /** Increments once per line added, so a poller can tell whether anything changed since it last looked. */
    [[nodiscard]] juce::uint64 getSequence() const noexcept;

    /** How many audio-thread lines have been dropped and not yet reported by a drain. */
    [[nodiscard]] int getPendingDroppedCount() const noexcept;

    /**
        Writes every kept line, formatted, one per line, creating the parent folder if needed.

        @returns whether the write succeeded.
    */
    bool saveTo(const juce::File& file) const;

    /** "HH:MM:SS.mmm [I] text", with D, I, W or E for the level. */
    [[nodiscard]] static juce::String format(const LogEntry& entry);

    /** How often the queued audio-thread lines are drained. */
    static constexpr int drainIntervalMs = 100;

    /** How many audio-thread lines can wait between two drains. */
    static constexpr int audioQueueCapacity = 256;

private:
    /** One queued audio-thread line; trivially copyable so the FIFO never allocates. */
    struct AudioEntry
    {
        LogLevel level;
        const char* messageTemplate;
        double valueA;
        double valueB;
        juce::uint32 queuedAtMs;
    };

    void timerCallback() override;

    /** Stores one finished line, dropping the oldest past capacity. Takes the lock. */
    void append(LogEntry entry);

    /** The line an AudioEntry becomes, with its placeholders filled. */
    [[nodiscard]] static juce::String expandTemplate(const AudioEntry& entry);

    /** The process-wide list of live instances, and the lock guarding it. */
    static std::vector<LogHistory*>& liveInstances();
    static juce::CriticalSection& liveInstancesLock();

    const int capacity;

    mutable juce::CriticalSection lock;
    std::deque<LogEntry> entries;
    std::atomic<juce::uint64> sequence { 0 };

    // One slot larger than the queue, because an AbstractFifo always keeps one slot empty.
    juce::AbstractFifo audioFifo { audioQueueCapacity + 1 };
    std::array<AudioEntry, audioQueueCapacity + 1> audioEntries {};
    std::atomic<int> droppedCount { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LogHistory)
};
```

`Constants.h` gains, beside the other buffer sizes:

```cpp
    // How many lines one instance's log keeps; the console's scrollback.
    static constexpr int logHistoryCapacity = 2000;
```

### Implementation notes — `LogHistory.cpp`

- The constructor registers `this` under `liveInstancesLock()`, installs the bridge when the list goes from
  0 to 1 and `juce::Logger::getCurrentLogger() == nullptr`, and calls `startTimer(drainIntervalMs)`.
- The destructor calls `stopTimer()`, unregisters, and when the list empties calls
  `juce::Logger::setCurrentLogger(nullptr)` only if the current logger is the bridge.
- The bridge is a `juce::Logger` subclass local to the `.cpp`, owned by a function-local static
  `std::unique_ptr`; `logMessage()` calls `broadcast(LogLevel::Info, message)` then
  `juce::Logger::outputDebugString(message)`.
- `add()` locks, pushes back, pops the front while `entries.size() > capacity`, then increments `sequence`.
- `addFromAudioThread()` uses `audioFifo.write(1)` scoped writes; with no free space it increments
  `droppedCount` and returns; `queuedAtMs` is `juce::Time::getMillisecondCounter()`.
- `drainAudioEntries()` reads every ready entry, timestamps each `now - (nowCounter - queuedAtMs)` ms,
  adds it, then exchanges `droppedCount` for 0 and, if it was non-zero, adds the Warning
  `"<n> audio-thread log lines were dropped"`.
- `broadcast()` copies the live list under its lock and calls `add()` on each copy entry while still holding
  it, so an instance cannot be destroyed mid-broadcast.

### Checkboxes

- [x] Write `src/Tests/UnitTests/LogHistoryTests.cpp` first (`juce::UnitTest("LogHistory", "Core")`,
  registry and state-machine category), with these cases, and watch them fail to compile:
  - [x] "the oldest line is dropped at capacity" — capacity 3, four adds, the first is gone and order holds.
  - [x] "the sequence counts every line" — two adds raise `getSequence()` by exactly 2.
  - [x] "audio-thread lines arrive in order with their values filled" — `"a {0}"` with 2 and `"b {1}"` with
    0 and 1.5 drain as `"a 2"` then `"b 1.5"`.
  - [x] "a full audio queue drops and reports the count" — `audioQueueCapacity + 3` queued lines drain as
    `audioQueueCapacity` lines plus one Warning naming 3, and `getPendingDroppedCount()` is 0 afterwards.
  - [x] "a broadcast reaches every live log and no destroyed one" — two instances receive it, a third
    destroyed beforehand does not crash anything.
  - [x] "juce::Logger output lands in every live log" — `juce::Logger::writeToLog("x")` appears as Info in
    two live instances; skip the case with a logged note if another logger was already current.
  - [x] "format writes the level letter" — an Error entry formats with `" [E] "`.
  - [x] "saveTo writes one line per entry" — to a temp file, line count equals entry count, file deleted after.
- [x] Create `src/Core/Logging/LogHistory.h` / `.cpp` with `python scripts/new_file.py --type cpp --name LogHistory --dest src/Core/Logging` and
  write the declaration and implementation above.
- [x] Add `logHistoryCapacity` to `Constants.h`.
- [x] Run `python scripts/run_unit_tests.py --filter LogHistory` until green, then the whole suite.
- [x] Add `Core/Logging/` with a one-line description to `docs/structure.md`.
- [x] Add a *Log history* entry to `docs/glossary.md`: one instance's bounded log, owned by its processor.
- [x] Create `docs/human-documentation/src/Core/Logging/LogHistory.md` recording why the log is per-instance,
  processor-owned, and templated on the audio thread.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Commit `feat(logging): add the per-instance log history`.

## 2. The processor logs

The event kinds §14.1 names start reaching the log, and the console's command history gets its processor-side home.

### `OvertoneEngine`

```cpp
    /**
        How many notes this block had to cut short because every voice was busy.

        Reset to zero at the start of processBlock(). Audio thread only.
    */
    [[nodiscard]] int getStealCountThisBlock() const noexcept { return stealCountThisBlock; }

private:
    int stealCountThisBlock = 0;
```

`processBlock()` sets `stealCountThisBlock = 0;` as its first statement, and `allocateNote()` increments it
immediately before the `return` that picks `oldestReleasing`/`oldestOfAll`.

### `AddictiveAudioProcessor`

```cpp
    /** This instance's log. Valid for as long as the processor is. */
    [[nodiscard]] LogHistory& getLogHistory() noexcept;

    /**
        The console's command history, kept here so it survives the console and the editor being rebuilt.

        Message thread only.
    */
    [[nodiscard]] juce::StringArray& getConsoleCommandHistory() noexcept;

private:
    // FIRST among the members, so it is constructed before and destroyed after everything that might log.
    LogHistory logHistory;

    juce::StringArray consoleCommandHistory;

    // Whether the previous block had a non-finite sample, so a run of them logs once. Audio thread only.
    bool outputWasNonFinite = false;
```

The six events:

| Where | Level | Text |
|---|---|---|
| end of `prepareToPlay()` | Info | `"Prepared at <rate, 0 decimals> Hz, <block>-sample blocks"` |
| `setStateInformation()`, invalid state | Warning | `"Preset state could not be parsed; nothing was loaded"` |
| `setStateInformation()`, after `replaceState()` | Info | `"Preset state loaded (<n> bytes)"` |
| end of `resetToDefaultState()` | Info | `"Init preset loaded"` |
| `processBlock()`, after the engine | Info (audio) | `"Voice stolen ({0} this block)"` with the steal count, only when it is non-zero |
| `processBlock()`, after the engine | Error (audio) | `"Non-finite output caught; block silenced"`, once per run of non-finite blocks |

The non-finite check scans every output sample with `std::isfinite`, clears the whole buffer when any
sample fails, and sits before `samplesRendered += ...`.

### Checkboxes

- [x] Add to `OvertoneEngineVoiceTests.cpp` first the case "a steal is counted for its block only": in the
  existing two-voice pool, the third note-on block reports 1 and the next silent block reports 0.
- [x] Add `getStealCountThisBlock()` and its counter to `OvertoneEngine`.
- [x] Add the log, the command history and `outputWasNonFinite` to the processor, `logHistory` declared
  first, with the two accessors.
- [x] Log the six events in the table.
- [x] Run the whole unit suite and `python scripts/run_null_tests.py`; every baseline must be unchanged,
  since a finite render is untouched.
- [x] Update the mirrored docs of `OvertoneEngine` and `PluginProcessor` under `docs/human-documentation/`
  with why the engine counts rather than logs and why the check silences the block.
- [x] Run `python scripts/check_comments.py`; clean.
- [x] Commit `feat(logging): log preparation, preset loads, voice steals and non-finite output`.
- [x] Tick this plan's boxes, set Status to finished, remove the ⛔ banner from plan 2 and mark it active.
