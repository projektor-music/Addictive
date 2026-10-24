/*
  ==============================================================================

    UserSettingsManagerTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/UserSettingsManager.h"

//==============================================================================

/**
    Covers UserSettingsManager's load/save behaviour, including that a missing file is not an error.

    Writes real files, in the system temp directory rather than anywhere in the repo, and mutates the
    process-wide settings singleton -- so these cases are not independent of each other by
    construction, only by the order they are written in.

    Not covered: what any consumer does with the values, or the absence of a version stamp.
*/
class UserSettingsManagerTests : public juce::UnitTest
{
public:
    UserSettingsManagerTests() : juce::UnitTest("UserSettingsManager", "Core") {}

    void runTest() override
    {
        beginTest("computer-keyboard notes default on standalone and off in a plugin");
        {
            // The defaults rather than the live instance, which an editor built by an earlier suite has
            // already loaded the developer's own settings file into.
            const auto& manager = UserSettingsManager::getDefaults();
            expect(manager.isQwertyNotesEnabled(true), "standalone should default to on");
            expect(! manager.isQwertyNotesEnabled(false), "a plugin should default to off");
        }

        beginTest("keyboard navigation defaults off in both wrappers");
        {
            // The defaults rather than the live instance, which an editor built by an earlier suite has
            // already loaded the developer's own settings file into.
            const auto& manager = UserSettingsManager::getDefaults();
            expect(! manager.isKeyboardNavigationEnabled(true));
            expect(! manager.isKeyboardNavigationEnabled(false));
        }

        beginTest("a missing file leaves settings at their defaults");
        {
            const auto missingFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                          .getChildFile("UserSettingsManagerTests_missing.json");
            missingFile.deleteFile();

            expect(!UserSettingsManager::getInstance().load(missingFile), "load() should report failure for a missing file");
            expectEquals(UserSettingsManager::getInstance().getOversamplingFactor(), 1,
                         "oversamplingFactor should stay at its default when the file is missing");
        }

        beginTest("a valid file overrides the default value");
        {
            const auto file = juce::File::createTempFile(".json");
            file.replaceWithText("{ \"oversamplingFactor\": 4 }");

            expect(UserSettingsManager::getInstance().load(file), "load() should report success for a valid file");
            expectEquals(UserSettingsManager::getInstance().getOversamplingFactor(), 4);

            file.deleteFile();

            // Restore the default so this singleton's state doesn't leak into later tests.
            const auto resetFile = juce::File::createTempFile(".json");
            resetFile.replaceWithText("{ \"oversamplingFactor\": 1 }");
            UserSettingsManager::getInstance().load(resetFile);
            resetFile.deleteFile();
        }

        beginTest("save() then load() round-trips every field, including editor size");
        {
            const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("UserSettingsManagerTests_roundtrip.json");
            file.deleteFile();

            auto& manager = UserSettingsManager::getInstance();
            manager.setOversamplingFactor(8);
            manager.setEditorWidth(1600);
            manager.setEditorHeight(900);
            manager.setActiveSkin("Night");
            manager.setConsoleOpen(true);
            manager.setConsoleInOsWindow(false);
            manager.setQwertyNotesEnabled(true, false);
            manager.setQwertyNotesEnabled(false, true);
            manager.setKeyboardNavigationEnabled(true, true);
            manager.setKeyboardNavigationEnabled(false, false);

            expect(manager.save(file), "save() should report success");

            manager.setOversamplingFactor(1);
            manager.setEditorWidth(1300);
            manager.setEditorHeight(700);
            manager.setActiveSkin({});
            manager.setConsoleOpen(false);
            manager.setConsoleInOsWindow(true);
            manager.setQwertyNotesEnabled(true, true);
            manager.setQwertyNotesEnabled(false, false);
            manager.setKeyboardNavigationEnabled(true, false);
            manager.setKeyboardNavigationEnabled(false, true);

            expect(manager.load(file), "load() should report success for the file just saved");
            expectEquals(manager.getOversamplingFactor(), 8);
            expectEquals(manager.getEditorWidth(), 1600);
            expectEquals(manager.getEditorHeight(), 900);
            expectEquals(manager.getActiveSkin(), juce::String("Night"));
            expect(manager.isConsoleOpen(), "consoleOpen should round-trip");
            expect(! manager.isConsoleInOsWindow(), "consoleInOsWindow should round-trip");
            expect(! manager.isQwertyNotesEnabled(true), "qwertyNotesStandalone should round-trip");
            expect(manager.isQwertyNotesEnabled(false), "qwertyNotesPlugin should round-trip");
            expect(manager.isKeyboardNavigationEnabled(true), "keyboardNavigationStandalone should round-trip");
            expect(! manager.isKeyboardNavigationEnabled(false), "keyboardNavigationPlugin should round-trip");

            file.deleteFile();

            // Restore the defaults so this singleton's state doesn't leak into later tests.
            manager.setOversamplingFactor(1);
            manager.setEditorWidth(1300);
            manager.setEditorHeight(700);
            manager.setActiveSkin({});
            manager.setConsoleOpen(false);
            manager.setConsoleInOsWindow(true);
            manager.setQwertyNotesEnabled(true, true);
            manager.setQwertyNotesEnabled(false, false);
            manager.setKeyboardNavigationEnabled(true, false);
        }
    }
};

static UserSettingsManagerTests userSettingsManagerTests;
