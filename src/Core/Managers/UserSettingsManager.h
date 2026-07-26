/*
  ==============================================================================

    UserSettingsManager.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Util/Constants.h"

//==============================================================================
/*
    Single owning manager for user-scoped preferences (matching ColorManager/FontManager/
    ConfigFactory's existing singleton pattern) -- as of the 2026-07-10 Manager/Importer merge, it
    also owns loading and saving its own file format directly, rather than delegating that to a
    separate Importer class. A Manager owns, vends, and persists its own format; the shared
    Core/FileHandling/JsonFileLoader helper covers only the generic parse boilerplate.

    User-scoped preferences, as opposed to preset content -- e.g. oversamplingFactor is personal
    to the user, not something a preset should carry (a sound can be deliberately authored around
    a specific oversampling setting, but the setting itself lives here).

    One getter/setter pair per preference field (oversamplingFactor, editorWidth, editorHeight
    today), not a single bulk struct -- matching ColorManager::get(Type)/set(Type)'s per-key
    shape, since preferences are expected to grow and a uniform per-field design scales the same
    way regardless of how many eventually exist. Add a new field here alongside its own
    getter/setter as preferences grow.
*/
class UserSettingsManager
{
public:
    static UserSettingsManager& getInstance();

    UserSettingsManager(const UserSettingsManager&) = delete;
    UserSettingsManager& operator=(const UserSettingsManager&) = delete;

    int getOversamplingFactor() const;
    void setOversamplingFactor(int value);

    // Defaults to the 1300x700 reference size -- restoring a persisted size is this field's own
    // job (see PluginEditor's constructor), not this Manager's; a fresh install with no saved
    // settings file should still open at the documented default.
    int getEditorWidth() const;
    void setEditorWidth(int value);
    int getEditorHeight() const;
    void setEditorHeight(int value);

    // Missing or unparseable files are not an error: settings simply stay at their current
    // values, matching a fresh install that hasn't saved any preferences yet.
    bool load(const juce::File& file);
    bool save(const juce::File& file) const;

private:
    UserSettingsManager() = default;

    int oversamplingFactor = 1;
    int editorWidth = Constants::width;
    int editorHeight = Constants::height;
};
