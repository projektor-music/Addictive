/*
  ==============================================================================

    UserSettingsManager.cpp

  ==============================================================================
*/

#include "UserSettingsManager.h"

#include "Core/FileHandling/JsonFileLoader.h"

//==============================================================================

UserSettingsManager& UserSettingsManager::getInstance()
{
    static UserSettingsManager instance;
    return instance;
}

int UserSettingsManager::getOversamplingFactor() const
{
    return oversamplingFactor;
}

void UserSettingsManager::setOversamplingFactor(int value)
{
    oversamplingFactor = value;
}

bool UserSettingsManager::load(const juce::File& file)
{
    auto data = JsonFileLoader::loadObject(file);
    if (!data.has_value())
    {
        juce::Logger::writeToLog(
            "UserSettingsManager: File does not exist, is empty, or could not be parsed, using defaults: "
            + file.getFullPathName());
        return false;
    }

    oversamplingFactor = static_cast<int>(data->getProperty("oversamplingFactor", oversamplingFactor));

    return true;
}

bool UserSettingsManager::save(const juce::File& file) const
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("oversamplingFactor", oversamplingFactor);

    return file.replaceWithText(juce::JSON::toString(juce::var(obj)));
}
