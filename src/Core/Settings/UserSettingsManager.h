/*
  ==============================================================================

    UserSettingsManager.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Settings/UserSettings.h"

//==============================================================================
/*
    Single owning manager for UserSettings (matching ColorManager/FontManager/ConfigFactory's
    existing singleton pattern), JSON-backed. Unlike those managers, load() takes the file path
    to read as a parameter rather than hardcoding a location internally: the real plugin passes
    the user's Documents/Addictive/ settings file at startup, while the test harness passes
    whatever fixture path a given test case names under tests/settings/*.json. Same class
    either way — only the caller-supplied path differs.
*/
class UserSettingsManager
{
public:
    static UserSettingsManager& getInstance();

    UserSettingsManager(const UserSettingsManager&) = delete;
    UserSettingsManager& operator=(const UserSettingsManager&) = delete;

    // Missing or unparseable files are not an error: settings simply stay at their defaults,
    // matching a fresh install that hasn't saved any preferences yet.
    bool load(const juce::File& file);

    const UserSettings& getSettings() const;

private:
    UserSettingsManager() = default;

    UserSettings settings;
};
