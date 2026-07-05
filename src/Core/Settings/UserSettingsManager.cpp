#include "UserSettingsManager.h"

UserSettingsManager& UserSettingsManager::getInstance()
{
    static UserSettingsManager instance;
    return instance;
}

bool UserSettingsManager::load(const juce::File& file)
{
    if (!file.existsAsFile())
    {
        juce::Logger::writeToLog("UserSettingsManager: File does not exist, using defaults: " + file.getFullPathName());
        return false;
    }

    juce::var data = juce::JSON::parse(file);

    if (!data.isObject())
    {
        juce::Logger::writeToLog("UserSettingsManager: Could not parse JSON, using defaults: " + file.getFullPathName());
        return false;
    }

    settings.oversamplingFactor = static_cast<int>(data.getProperty("oversamplingFactor", settings.oversamplingFactor));

    return true;
}

const UserSettings& UserSettingsManager::getSettings() const
{
    return settings;
}
