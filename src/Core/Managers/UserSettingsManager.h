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
    existing singleton pattern) -- vends and stores, never parses a file itself; that's
    UserSettingsImporter's job (see Core/Importers/UserSettingsImporter.h), matching the
    Manager/Importer split ColorManager/GraphicsImporter already established.

    One setter per UserSettings field (setOversamplingFactor() today), not a single bulk
    setSettings(const UserSettings&) -- matching ColorManager::set()'s per-key shape, since
    UserSettings is expected to grow and a uniform setter-per-field design scales the same way
    regardless of how many preferences eventually exist. Add a new field here alongside its own
    setter as UserSettings grows.
*/
class UserSettingsManager
{
public:
    static UserSettingsManager& getInstance();

    UserSettingsManager(const UserSettingsManager&) = delete;
    UserSettingsManager& operator=(const UserSettingsManager&) = delete;

    const UserSettings& getSettings() const;

    void setOversamplingFactor(int value);

private:
    UserSettingsManager() = default;

    UserSettings settings;
};
