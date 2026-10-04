/*
  ==============================================================================

    CommandInterpreterTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Console/CommandHistory.h"
#include "Console/CommandInterpreter.h"
#include "Core/Logging/LogHistory.h"
#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Reflection/EnumNames.h"
#include "Core/Managers/UserSettingsManager.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/SkinManager.h"

//==============================================================================

/**
    Pins the console's command language: what each line does to the configs, the skins and the log,
    how Tab completes a partial line, and how Up/Down browse the history.

    Every config, the captured defaults and both active skin names are process-wide, so the last case
    restores them.
*/
class CommandInterpreterTests : public juce::UnitTest
{
public:
    CommandInterpreterTests() : juce::UnitTest("CommandInterpreter", "Core") {}

    void runTest() override
    {
        auto& skins = SkinManager::getInstance();
        auto& settings = UserSettingsManager::getInstance();
        const auto originalSkinName = skins.getActiveSkinName();
        const auto originalSettingsSkin = settings.getActiveSkin();

        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("CommandInterpreterTests");
        root.deleteRecursively();

        LogHistory log;
        int relayoutCount = 0;

        CommandInterpreter::Context context;
        context.log = &log;
        context.relayout = [&relayoutCount] { ++relayoutCount; };
        context.persistSettings = [] {};
        context.skinsFolder = root.getChildFile("Skins");
        context.logsFolder = root.getChildFile("Logs");

        CommandInterpreter interpreter(context);

        startFromDefaults();

        beginTest("a write changes the config and broadcasts the change");
        {
            interpreter.execute("config.Edge.TextEntry_Margin.top = 9");
            expectEquals(top(), 9);
            expect(lastEntry(log).highlight, "a config change is highlighted");
            expect(lastEntry(log).level == LogLevel::Info, lastEntry(log).text);
        }

        beginTest("config.get prints the value and its type");
        {
            interpreter.execute("config.get Edge.TextEntry_Margin.top");
            expect(lastEntry(log).text.endsWith("= 9 (int)"), lastEntry(log).text);
        }

        beginTest("config.list prints a family's matching keys on one line");
        {
            interpreter.execute("config.list Edge.TextEntry_");
            expectEquals(lastEntry(log).text, juce::String("TextEntry_Margin, TextEntry_Padding"));
            expect(lastEntry(log).level == LogLevel::Info, lastEntry(log).text);
        }

        beginTest("config.list refuses a path past the key and names config.get");
        {
            interpreter.execute("config.list Edge.TextEntry_Margin.top");
            expect(lastEntry(log).level == LogLevel::Warning, lastEntry(log).text);
            expect(lastEntry(log).text.contains("config.get"), lastEntry(log).text);
        }

        beginTest("a refused write logs an error and changes nothing");
        {
            interpreter.execute("config.Edge.TextEntry_Margin.top = abc");
            expectEquals(top(), 9);
            expect(lastEntry(log).level == LogLevel::Error, lastEntry(log).text);
        }

        beginTest("a write with no = explains the form");
        {
            interpreter.execute("config.Edge.TextEntry_Margin.top 4");
            expect(lastEntry(log).level == LogLevel::Error, lastEntry(log).text);
            expectEquals(lastEntry(log).text, juce::String("config writes are config.<path> = <value>"));
            expectEquals(top(), 9);
        }

        beginTest("an unknown command is an error naming it");
        {
            interpreter.execute("frobnicate now");
            expect(lastEntry(log).level == LogLevel::Error, lastEntry(log).text);
            expect(lastEntry(log).text.contains("'frobnicate'"), lastEntry(log).text);
        }

        beginTest("repaint calls the relayout hook once");
        {
            relayoutCount = 0;
            interpreter.execute("repaint");
            expectEquals(relayoutCount, 1);
        }

        beginTest("a quoted skin name is unquoted");
        {
            interpreter.execute("skin.save \"My Skin\"");
            expect(context.skinsFolder.getChildFile("My Skin.json").existsAsFile(), lastEntry(log).text);
            expectEquals(skins.getActiveSkinName(), juce::String("My Skin"));
        }

        beginTest("a skin name holding a path is refused");
        {
            interpreter.execute("skin.save ../x");
            expect(lastEntry(log).level == LogLevel::Error, lastEntry(log).text);
            expect(! root.getChildFile("x.json").exists(), "nothing is written outside the skins folder");
        }

        beginTest("loading a missing skin is an error and changes nothing");
        {
            relayoutCount = 0;
            interpreter.execute("skin.load Missing");
            expect(lastEntry(log).level == LogLevel::Error, lastEntry(log).text);
            expectEquals(top(), 9);
            expectEquals(skins.getActiveSkinName(), juce::String("My Skin"));
            expectEquals(relayoutCount, 0);
        }

        beginTest("log.save writes the log");
        {
            interpreter.execute("log.save test");
            const auto file = context.logsFolder.getChildFile("test.txt");
            expect(file.existsAsFile(), lastEntry(log).text);

            juce::StringArray lines;
            file.readLines(lines);
            lines.removeEmptyStrings();

            // The "Log saved" line is added after the file is written.
            expectEquals(lines.size(), (int) log.getEntries().size() - 1);
        }

        beginTest("Default cannot be saved over");
        {
            interpreter.execute("skin.save default");
            expect(lastEntry(log).level == LogLevel::Error, lastEntry(log).text);
            expect(! context.skinsFolder.getChildFile("Default.json").exists(), "no Default file is written");
        }

        beginTest("loading Default reports what it reset");
        {
            startFromDefaults();
            const auto defaultTop = top();

            interpreter.execute("config.Edge.TextEntry_Margin.top = 9");
            interpreter.execute("skin.load Default");
            expectEquals(lastEntry(log).text, juce::String("Skin 'Default' loaded: 1 values reset"));
            expectEquals(top(), defaultTop);
        }

        beginTest("completion finishes one word at a time");
        {
            expectEquals(interpreter.complete("con").line, juce::String("config."));
            expectEquals(interpreter.complete("config.g").line, juce::String("config.get "));
            expectEquals(interpreter.complete("config.Edge.TextEntry_M").line, juce::String("config.Edge.TextEntry_Margin."));
            expectEquals(interpreter.complete("config.Edge.TextEntry_Margin.to").line,
                         juce::String("config.Edge.TextEntry_Margin.top = "));

            const auto colours = interpreter.complete("config.Color.Background_");
            expectEquals(colours.line, juce::String("config.Color.Background_"));
            expectEquals(colours.candidates.size(), 4);
        }

        beginTest("a value completes after =");
        {
            expectEquals(interpreter.complete("config.TextLabelStatic.TuningTextLabelStatic.italic = t").line,
                         juce::String("config.TextLabelStatic.TuningTextLabelStatic.italic = true"));

            const auto fonts = interpreter.complete("config.TextEntry.TextEntry.font = ");
            expectEquals(fonts.line, juce::String("config.TextEntry.TextEntry.font = "));
            expect(fonts.candidates == EnumNames::allNames<FontManager::Type>(), "every font name is a candidate");
            expectEquals(fonts.candidatePrefix, juce::String("config.TextEntry.TextEntry.font = "));
        }

        beginTest("a candidate's prefix rebuilds its line");
        {
            const auto roles = interpreter.complete("config.StateColor.TextEntry_Background.");
            expectEquals(roles.candidatePrefix, juce::String("config."));
            expectEquals(interpreter.complete(roles.candidatePrefix + roles.candidates[0]).line,
                         juce::String("config.StateColor.TextEntry_Background.base = "));
        }

        beginTest("history browses back, forward and home");
        {
            juce::StringArray storage;
            CommandHistory history(storage);
            history.add("a");
            history.add("b");

            expect(history.previous("draft") == juce::String("b"));
            expect(history.previous("ignored") == juce::String("a"));
            expect(! history.previous("ignored").has_value(), "nothing is older than the oldest");

            expect(history.next() == juce::String("b"));
            expect(history.next() == juce::String("draft"));
            expect(! history.next().has_value(), "next does nothing when not browsing");
        }

        beginTest("history skips empty lines and repeats and keeps only its capacity");
        {
            juce::StringArray storage;
            CommandHistory history(storage);
            history.add("a");
            history.add("");
            history.add("a");
            expectEquals(storage.size(), 1);

            for (int i = 0; i < CommandHistory::capacity + 5; ++i)
                history.add("line " + juce::String(i));

            expectEquals(storage.size(), CommandHistory::capacity);
            expectEquals(storage[storage.size() - 1], "line " + juce::String(CommandHistory::capacity + 4));
        }

        skins.resetToDefaults();
        skins.setActiveSkinName(originalSkinName);
        settings.setActiveSkin(originalSettingsSkin);
        root.deleteRecursively();
    }

private:
    /** Puts every value back at Default.json's and captures that as the defaults. */
    static void startFromDefaults()
    {
        auto& skins = SkinManager::getInstance();
        skins.resetToDefaults();
        ColorManager::getInstance().loadFromString(juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));
        skins.captureDefaults();
    }

    /** TextEntry_Margin's current top. */
    static int top()
    {
        return ConfigFactory::getInstance().getEdgeConfig(ConfigKeys::TextEntry_Margin).getTop();
    }

    /** The newest line in `log`. */
    static LogEntry lastEntry(const LogHistory& log)
    {
        const auto entries = log.getEntries();
        return entries.empty() ? LogEntry {} : entries.back();
    }
};

static CommandInterpreterTests commandInterpreterTests;
