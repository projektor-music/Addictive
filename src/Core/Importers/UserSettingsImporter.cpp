/*
  ==============================================================================

    UserSettingsImporter.cpp

  ==============================================================================
*/

#include "UserSettingsImporter.h"

//==============================================================================

bool UserSettingsImporter::load(const juce::File& file)
{
    if (!file.existsAsFile())
    {
        juce::Logger::writeToLog("UserSettingsImporter: File does not exist, using defaults: " + file.getFullPathName());
        return false;
    }

    juce::var data = juce::JSON::parse(file);

    if (!data.isObject())
    {
        juce::Logger::writeToLog("UserSettingsImporter: Could not parse JSON, using defaults: " + file.getFullPathName());
        return false;
    }

    auto& manager = UserSettingsManager::getInstance();

    manager.setOversamplingFactor(static_cast<int>(
        data.getProperty("oversamplingFactor", manager.getSettings().oversamplingFactor)));

    return true;
}
