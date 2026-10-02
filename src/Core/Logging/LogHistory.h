/*
  ==============================================================================

    LogHistory.h
    Created: 30 Sep 2026 10:05:42pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Util/Constants.h"

#include <array>
#include <atomic>
#include <deque>
#include <vector>

//==============================================================================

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

    /** Whether this line reports a config change, the one thing the terminal draws in its highlight colour. */
    bool highlight = false;
};

/** Every kept line and the sequence they correspond to, read under one lock so the two cannot disagree. */
struct LogSnapshot
{
    std::vector<LogEntry> entries;
    juce::uint64 sequence = 0;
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

        @param level           the line's level.
        @param messageTemplate a string literal (it must outlive the drain), where "{0}" and "{1}" are
                               replaced by the two values; a value prints without decimals when it is a
                               whole number and with up to three otherwise.
        @param valueA          the value "{0}" is replaced by.
        @param valueB          the value "{1}" is replaced by.
    */
    void addFromAudioThread(LogLevel level, const char* messageTemplate,
                            double valueA = 0.0, double valueB = 0.0) noexcept;

    /** Moves every queued audio-thread line into the history. Message thread only; the timer calls it every drainIntervalMs. */
    void drainAudioEntries();

    /** A copy of every kept line, oldest first. */
    [[nodiscard]] std::vector<LogEntry> getEntries() const;

    /** Increments once per line added, so a poller can tell whether anything changed since it last looked. */
    [[nodiscard]] juce::uint64 getSequence() const noexcept;

    /** A copy of every kept line, oldest first, with the sequence number of the newest. */
    [[nodiscard]] LogSnapshot getSnapshot() const;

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

    /** The process-wide list of live instances; guarded by liveInstancesLock(). */
    static std::vector<LogHistory*>& liveInstances();

    /** The lock guarding liveInstances(). */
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
