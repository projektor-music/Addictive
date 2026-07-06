#include "UserSettingsManager.h"

UserSettingsManager& UserSettingsManager::getInstance()
{
    static UserSettingsManager instance;
    return instance;
}

const UserSettings& UserSettingsManager::getSettings() const
{
    return settings;
}

void UserSettingsManager::setOversamplingFactor(int value)
{
    settings.oversamplingFactor = value;
}
