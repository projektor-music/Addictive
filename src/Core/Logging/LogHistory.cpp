/*
  ==============================================================================

    LogHistory.cpp
    Created: 30 Sep 2026 10:05:42pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "LogHistory.h"

#include <algorithm>
#include <cmath>
#include <memory>

//==============================================================================

namespace
{
    /** Routes juce::Logger lines into every live log at Info, and still to the debugger. */
    class LoggerBridge  : public juce::Logger
    {
    protected:
        void logMessage(const juce::String& message) override
        {
            LogHistory::broadcast(LogLevel::Info, message);
            juce::Logger::outputDebugString(message);
        }
    };

    /** The one bridge, created on first install and kept for the process's lifetime. */
    std::unique_ptr<LoggerBridge>& bridge()
    {
        static std::unique_ptr<LoggerBridge> instance;
        return instance;
    }

    /** A template value: no decimals when whole, up to three otherwise, without trailing zeros. */
    juce::String formatValue(double value)
    {
        if (std::isfinite(value) && value == std::round(value))
            return juce::String((juce::int64) value);

        auto text = juce::String(value, 3);

        if (text.containsChar('.'))
            text = text.trimCharactersAtEnd("0").trimCharactersAtEnd(".");

        return text;
    }

    /** The single-letter tag format() writes for a level. */
    juce::String levelLetter(LogLevel level)
    {
        switch (level)
        {
            case LogLevel::Debug:   return "D";
            case LogLevel::Info:    return "I";
            case LogLevel::Warning: return "W";
            case LogLevel::Error:   return "E";
        }

        return "?";
    }
}

//==============================================================================

LogHistory::LogHistory(int capacity)
    : capacity(juce::jmax(1, capacity))
{
    {
        const juce::ScopedLock scopedLock(liveInstancesLock());
        auto& instances = liveInstances();
        instances.push_back(this);

        if (instances.size() == 1 && juce::Logger::getCurrentLogger() == nullptr)
        {
            if (bridge() == nullptr)
                bridge() = std::make_unique<LoggerBridge>();

            juce::Logger::setCurrentLogger(bridge().get());
        }
    }

    startTimer(drainIntervalMs);
}

LogHistory::~LogHistory()
{
    stopTimer();

    const juce::ScopedLock scopedLock(liveInstancesLock());
    auto& instances = liveInstances();
    instances.erase(std::remove(instances.begin(), instances.end(), this), instances.end());

    if (instances.empty() && juce::Logger::getCurrentLogger() == bridge().get())
        juce::Logger::setCurrentLogger(nullptr);
}

void LogHistory::add(LogLevel level, const juce::String& text, bool highlight)
{
    LogEntry entry;
    entry.time = juce::Time::getCurrentTime();
    entry.level = level;
    entry.text = text;
    entry.highlight = highlight;

    append(std::move(entry));
}

void LogHistory::broadcast(LogLevel level, const juce::String& text, bool highlight)
{
    // The live-list lock stays held across every add, so no instance can be destroyed mid-broadcast.
    const juce::ScopedLock scopedLock(liveInstancesLock());
    const auto instances = liveInstances();

    for (auto* instance : instances)
        instance->add(level, text, highlight);
}

void LogHistory::addFromAudioThread(LogLevel level, const char* messageTemplate,
                                    double valueA, double valueB) noexcept
{
    if (audioFifo.getFreeSpace() < 1)
    {
        droppedCount.fetch_add(1);
        return;
    }

    const auto write = audioFifo.write(1);
    write.forEach([&] (int index)
    {
        audioEntries[(size_t) index] = { level, messageTemplate, valueA, valueB,
                                         juce::Time::getMillisecondCounter() };
    });
}

void LogHistory::drainAudioEntries()
{
    const auto now = juce::Time::getCurrentTime();
    const auto nowCounter = juce::Time::getMillisecondCounter();

    {
        const auto read = audioFifo.read(audioFifo.getNumReady());
        read.forEach([&] (int index)
        {
            const auto& queued = audioEntries[(size_t) index];

            LogEntry entry;
            entry.time = now - juce::RelativeTime::milliseconds((juce::int64) (nowCounter - queued.queuedAtMs));
            entry.level = queued.level;
            entry.text = expandTemplate(queued);

            append(std::move(entry));
        });
    }

    if (const auto dropped = droppedCount.exchange(0); dropped != 0)
        add(LogLevel::Warning, juce::String(dropped) + " audio-thread log lines were dropped");
}

std::vector<LogEntry> LogHistory::getEntries() const
{
    const juce::ScopedLock scopedLock(lock);
    return std::vector<LogEntry>(entries.begin(), entries.end());
}

juce::uint64 LogHistory::getSequence() const noexcept
{
    return sequence.load();
}

LogSnapshot LogHistory::getSnapshot() const
{
    // Consistent because append() increments the sequence while holding this same lock.
    const juce::ScopedLock scopedLock(lock);
    return { std::vector<LogEntry>(entries.begin(), entries.end()), sequence.load() };
}

int LogHistory::getPendingDroppedCount() const noexcept
{
    return droppedCount.load();
}

bool LogHistory::saveTo(const juce::File& file) const
{
    if (! file.getParentDirectory().createDirectory())
        return false;

    juce::String text;

    for (const auto& entry : getEntries())
        text << format(entry) << juce::newLine;

    return file.replaceWithText(text);
}

juce::String LogHistory::format(const LogEntry& entry)
{
    return entry.time.formatted("%H:%M:%S.") + juce::String(entry.time.getMilliseconds()).paddedLeft('0', 3)
           + " [" + levelLetter(entry.level) + "] " + entry.text;
}

void LogHistory::timerCallback()
{
    drainAudioEntries();
}

void LogHistory::append(LogEntry entry)
{
    const juce::ScopedLock scopedLock(lock);
    entries.push_back(std::move(entry));

    while ((int) entries.size() > capacity)
        entries.pop_front();

    sequence.fetch_add(1);
}

juce::String LogHistory::expandTemplate(const AudioEntry& entry)
{
    return juce::String(entry.messageTemplate)
               .replace("{0}", formatValue(entry.valueA))
               .replace("{1}", formatValue(entry.valueB));
}

std::vector<LogHistory*>& LogHistory::liveInstances()
{
    static std::vector<LogHistory*> instances;
    return instances;
}

juce::CriticalSection& LogHistory::liveInstancesLock()
{
    static juce::CriticalSection instancesLock;
    return instancesLock;
}
