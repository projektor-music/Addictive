/*
  ==============================================================================

    UserSettingsImporter.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/UserSettingsManager.h"

//==============================================================================
/*
    Parses a UserSettings JSON file and pushes each value it finds onto
    UserSettingsManager via its own per-field setter -- mirroring GraphicsImporter's
    ColorManager::set()-per-key shape. UserSettingsManager never parses a file itself; this is
    the only place that does.
*/

class UserSettingsImporter
{
public:
    // Missing or unparseable files are not an error: settings simply stay at their defaults,
    // matching a fresh install that hasn't saved any preferences yet.
    static bool load(const juce::File& file);
};
