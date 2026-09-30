# LogHistory

## Related docs

- [Log history](docs/glossary.md#log-history) in the glossary.
- [`docs/plugin-vision.md`](docs/plugin-vision.md), §14.1, where the command window's logging was grilled.

## Role

One plugin instance's bounded log, fed from any thread, which the command window displays.

## Design reasoning

- **Per-instance, with global lines copied in:** each processor owns its history and process-global code reaches every live one through `broadcast()`; *rejected:* one shared, instance-tagged log.
- **Processor-owned:** the history lives beside the processor so a reopened console shows what was logged while it was closed; *rejected:* a console window outliving the editor, because that means UI owned outside the editor.
- **Templated on the audio thread:** the audio thread queues a string-literal template plus two numbers and the message thread formats them, because the CRT's number formatting is not guaranteed lock-free.
- **Overflow is dropped and counted**, never blocking, and the count arrives as one Warning line on the next drain.
- **Memory only:** nothing is written to disk except through `saveTo()`; *rejected:* an always-on session file.
- **Levels filter display, never capture:** every line is kept whatever its level.
- The audio FIFO is one slot larger than `audioQueueCapacity`, because a `juce::AbstractFifo` always keeps one slot empty.

## History & evolution

- 2026-09-30: created as the first step of the command window, to the design grilled that day.

## Reference

- `LogLevel` — Debug, Info, Warning, Error, in ascending order.
- `LogEntry` — one line: `time`, `level`, `text`, and `highlight` for config-change lines.
- `LogHistory(int capacity)` — registers the instance, installs the `juce::Logger` bridge when none is current, starts the drain timer.
- `~LogHistory()` — stops the timer, unregisters, removes the bridge with the last instance.
- `add()` — appends one line timestamped now; locks and allocates.
- `broadcast()` — `add()` on every live instance, holding the live-list lock throughout.
- `addFromAudioThread()` — queues one templated line without locking or allocating; counts a drop when full.
- `drainAudioEntries()` — formats every queued line into the history and reports the drop count.
- `getEntries()` — a copy of every kept line, oldest first.
- `getSequence()` — increments per line, for pollers.
- `getPendingDroppedCount()` — drops not yet reported.
- `saveTo()` — writes every formatted line to a file.
- `format()` — `HH:MM:SS.mmm [L] text`.
- `drainIntervalMs`, `audioQueueCapacity` — the drain period and the audio queue's size.
- `AudioEntry` — one queued line: level, template, two values, queue time.
- `timerCallback()` — drains.
- `append()` — stores one finished line and trims to capacity.
- `expandTemplate()` — fills `{0}` and `{1}`.
- `liveInstances()`, `liveInstancesLock()` — the process-wide registry and its lock.
- `capacity`, `lock`, `entries`, `sequence` — the bounded history and its change counter.
- `audioFifo`, `audioEntries`, `droppedCount` — the audio-thread queue.
- The `.cpp`'s `LoggerBridge` — a `juce::Logger` that broadcasts at Info and forwards to the debugger.

## Source files

**Documents this file:**
- [`src/Core/Logging/LogHistory.h`](src/Core/Logging/LogHistory.h)
- [`src/Core/Logging/LogHistory.cpp`](src/Core/Logging/LogHistory.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
