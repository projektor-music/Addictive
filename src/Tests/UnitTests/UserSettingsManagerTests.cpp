#include <JuceHeader.h>

#include "Core/Importers/UserSettingsImporter.h"
#include "Core/Managers/UserSettingsManager.h"

//==============================================================================

class UserSettingsManagerTests : public juce::UnitTest
{
public:
    UserSettingsManagerTests() : juce::UnitTest("UserSettingsManager", "Core") {}

    void runTest() override
    {
        beginTest("a missing file leaves settings at their defaults");
        {
            const auto missingFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                          .getChildFile("UserSettingsManagerTests_missing.json");
            missingFile.deleteFile();

            expect(!UserSettingsImporter::load(missingFile), "load() should report failure for a missing file");
            expectEquals(UserSettingsManager::getInstance().getSettings().oversamplingFactor, 1,
                         "oversamplingFactor should stay at its default when the file is missing");
        }

        beginTest("a valid file overrides the default value");
        {
            const auto file = juce::File::createTempFile(".json");
            file.replaceWithText("{ \"oversamplingFactor\": 4 }");

            expect(UserSettingsImporter::load(file), "load() should report success for a valid file");
            expectEquals(UserSettingsManager::getInstance().getSettings().oversamplingFactor, 4);

            file.deleteFile();

            // Restore the default so this singleton's state doesn't leak into later tests.
            const auto resetFile = juce::File::createTempFile(".json");
            resetFile.replaceWithText("{ \"oversamplingFactor\": 1 }");
            UserSettingsImporter::load(resetFile);
            resetFile.deleteFile();
        }
    }
};

static UserSettingsManagerTests userSettingsManagerTests;
