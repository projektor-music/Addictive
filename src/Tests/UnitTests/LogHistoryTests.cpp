/*
  ==============================================================================

    LogHistoryTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include <memory>

#include "Core/Logging/LogHistory.h"

//==============================================================================

/**
    Pins LogHistory's bounded history, its audio-thread queue and its reach across live instances.

    Headless: the drain timer never fires without a message loop, so every case drains by hand.
*/
class LogHistoryTests : public juce::UnitTest
{
public:
    LogHistoryTests() : juce::UnitTest("LogHistory", "Core") {}

    void runTest() override
    {
        beginTest("the oldest line is dropped at capacity");
        {
            LogHistory log(3);
            log.add(LogLevel::Info, "a");
            log.add(LogLevel::Info, "b");
            log.add(LogLevel::Info, "c");
            log.add(LogLevel::Info, "d");

            expect(texts(log) == juce::StringArray { "b", "c", "d" }, texts(log).joinIntoString(","));
        }

        beginTest("the sequence counts every line");
        {
            LogHistory log(10);
            const auto before = log.getSequence();
            log.add(LogLevel::Info, "a");
            log.add(LogLevel::Warning, "b");

            expect(log.getSequence() == before + 2, "two adds should raise the sequence by exactly two");
        }

        beginTest("a snapshot's sequence matches its entries");
        {
            LogHistory log(10);
            log.add(LogLevel::Info, "a");
            log.add(LogLevel::Info, "b");
            log.add(LogLevel::Info, "c");

            const auto snapshot = log.getSnapshot();

            expectEquals((int) snapshot.entries.size(), 3);
            expect(snapshot.sequence == log.getSequence(), "the snapshot's sequence should match the log's");
        }

        beginTest("audio-thread lines arrive in order with their values filled");
        {
            LogHistory log(10);
            log.addFromAudioThread(LogLevel::Info, "a {0}", 2.0);
            log.addFromAudioThread(LogLevel::Error, "b {1}", 0.0, 1.5);
            log.drainAudioEntries();

            expect(texts(log) == juce::StringArray { "a 2", "b 1.5" }, texts(log).joinIntoString(","));
            expect(log.getEntries().back().level == LogLevel::Error, "a queued line keeps its level");
        }

        beginTest("a full audio queue drops and reports the count");
        {
            LogHistory log(LogHistory::audioQueueCapacity + 10);

            for (int line = 0; line < LogHistory::audioQueueCapacity + 3; ++line)
                log.addFromAudioThread(LogLevel::Info, "line {0}", (double) line);

            expectEquals(log.getPendingDroppedCount(), 3);

            log.drainAudioEntries();
            const auto entries = log.getEntries();

            expectEquals((int) entries.size(), LogHistory::audioQueueCapacity + 1);
            expect(entries.back().level == LogLevel::Warning, "the drop report should be a Warning");
            expect(entries.back().text.startsWith("3 "), entries.back().text);
            expectEquals(log.getPendingDroppedCount(), 0);
        }

        beginTest("a broadcast reaches every live log and no destroyed one");
        {
            LogHistory first(10);
            LogHistory second(10);

            {
                auto destroyed = std::make_unique<LogHistory>(10);
                destroyed.reset();
            }

            LogHistory::broadcast(LogLevel::Warning, "everyone");

            expect(texts(first).contains("everyone"), "the first live log should receive the broadcast");
            expect(texts(second).contains("everyone"), "the second live log should receive the broadcast");
        }

        beginTest("juce::Logger output lands in every live log");
        {
            if (juce::Logger::getCurrentLogger() != nullptr)
            {
                logMessage("Skipped: another juce::Logger was already current, so the bridge is not installed.");
            }
            else
            {
                {
                    LogHistory first(10);
                    LogHistory second(10);

                    juce::Logger::writeToLog("x");

                    for (auto* log : { &first, &second })
                    {
                        const auto entries = log->getEntries();
                        expect(! entries.empty() && entries.back().text == "x", "the logger line should arrive");
                        expect(! entries.empty() && entries.back().level == LogLevel::Info, "logger lines are Info");
                    }
                }

                expect(juce::Logger::getCurrentLogger() == nullptr, "the last log should remove the bridge");
            }
        }

        beginTest("format writes the level letter");
        {
            LogEntry entry;
            entry.time = juce::Time::getCurrentTime();
            entry.level = LogLevel::Error;
            entry.text = "boom";

            expect(LogHistory::format(entry).contains(" [E] boom"), LogHistory::format(entry));
        }

        beginTest("saveTo writes one line per entry");
        {
            LogHistory log(10);
            log.add(LogLevel::Debug, "a");
            log.add(LogLevel::Info, "b");
            log.add(LogLevel::Warning, "c");

            const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                  .getChildFile("AddictiveLogHistoryTests")
                                  .getChildFile("log.txt");

            expect(log.saveTo(file), "the write should succeed");

            juce::StringArray lines;
            file.readLines(lines);
            lines.removeEmptyStrings();
            expectEquals(lines.size(), 3);

            file.getParentDirectory().deleteRecursively();
        }
    }

private:
    /** Every kept line's text, oldest first. */
    [[nodiscard]] static juce::StringArray texts(const LogHistory& log)
    {
        juce::StringArray result;

        for (const auto& entry : log.getEntries())
            result.add(entry.text);

        return result;
    }
};

static LogHistoryTests logHistoryTests;
