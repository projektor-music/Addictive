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

const UserSettingsManager& UserSettingsManager::getDefaults()
{
    static const UserSettingsManager defaults;
    return defaults;
}

int UserSettingsManager::getOversamplingFactor() const
{
    return oversamplingFactor;
}

void UserSettingsManager::setOversamplingFactor(int value)
{
    oversamplingFactor = value;
}

int UserSettingsManager::getDistortionOversamplingFactor() const
{
    return distortionOversamplingFactor;
}

void UserSettingsManager::setDistortionOversamplingFactor(const int value)
{
    distortionOversamplingFactor = value == 1 || value == 2 || value == 4 || value == 8 || value == 16 ? value : 4;
}

int UserSettingsManager::getEditorWidth() const
{
    return editorWidth;
}

void UserSettingsManager::setEditorWidth(int value)
{
    editorWidth = value;
}

int UserSettingsManager::getEditorHeight() const
{
    return editorHeight;
}

void UserSettingsManager::setEditorHeight(int value)
{
    editorHeight = value;
}

juce::String UserSettingsManager::getActiveSkin() const
{
    return activeSkin;
}

void UserSettingsManager::setActiveSkin(const juce::String& name)
{
    activeSkin = name;
}

bool UserSettingsManager::isConsoleOpen() const
{
    return consoleOpen;
}

void UserSettingsManager::setConsoleOpen(bool open)
{
    consoleOpen = open;
}

bool UserSettingsManager::isConsoleInOsWindow() const
{
    return consoleInOsWindow;
}

void UserSettingsManager::setConsoleInOsWindow(bool inOsWindow)
{
    consoleInOsWindow = inOsWindow;
}

bool UserSettingsManager::isQwertyNotesEnabled(bool standalone) const
{
    return standalone ? qwertyNotesStandalone : qwertyNotesPlugin;
}

void UserSettingsManager::setQwertyNotesEnabled(bool standalone, bool enabled)
{
    (standalone ? qwertyNotesStandalone : qwertyNotesPlugin) = enabled;
}

bool UserSettingsManager::isKeyboardNavigationEnabled(bool standalone) const
{
    return standalone ? keyboardNavigationStandalone : keyboardNavigationPlugin;
}

void UserSettingsManager::setKeyboardNavigationEnabled(bool standalone, bool enabled)
{
    (standalone ? keyboardNavigationStandalone : keyboardNavigationPlugin) = enabled;
}

int UserSettingsManager::getManualLevel() const
{
    return manualLevel;
}

void UserSettingsManager::setManualLevel(int level)
{
    manualLevel = juce::jlimit(0, 2, level);
}

bool UserSettingsManager::isManualViewerInOsWindow() const
{
    return manualViewerInOsWindow;
}

void UserSettingsManager::setManualViewerInOsWindow(bool inOsWindow)
{
    manualViewerInOsWindow = inOsWindow;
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
    setDistortionOversamplingFactor(static_cast<int>(data->getProperty("distortionOversamplingFactor", distortionOversamplingFactor)));
    editorWidth = static_cast<int>(data->getProperty("editorWidth", editorWidth));
    editorHeight = static_cast<int>(data->getProperty("editorHeight", editorHeight));
    activeSkin = data->getProperty("activeSkin", activeSkin).toString();
    consoleOpen = static_cast<bool>(data->getProperty("consoleOpen", consoleOpen));
    consoleInOsWindow = static_cast<bool>(data->getProperty("consoleInOsWindow", consoleInOsWindow));
    qwertyNotesStandalone = static_cast<bool>(data->getProperty("qwertyNotesStandalone", qwertyNotesStandalone));
    qwertyNotesPlugin = static_cast<bool>(data->getProperty("qwertyNotesPlugin", qwertyNotesPlugin));
    keyboardNavigationStandalone = static_cast<bool>(data->getProperty("keyboardNavigationStandalone", keyboardNavigationStandalone));
    keyboardNavigationPlugin = static_cast<bool>(data->getProperty("keyboardNavigationPlugin", keyboardNavigationPlugin));
    manualLevel = juce::jlimit(0, 2, static_cast<int>(data->getProperty("manualLevel", manualLevel)));
    manualViewerInOsWindow = static_cast<bool>(data->getProperty("manualViewerInOsWindow", manualViewerInOsWindow));

    return true;
}

bool UserSettingsManager::save(const juce::File& file) const
{
    // A fresh install has no settings folder yet -- create it rather than requiring every caller
    // to know that. No-op (and harmless) if the folder already exists.
    file.getParentDirectory().createDirectory();

    auto* obj = new juce::DynamicObject();
    obj->setProperty("oversamplingFactor", oversamplingFactor);
    obj->setProperty("distortionOversamplingFactor", distortionOversamplingFactor);
    obj->setProperty("editorWidth", editorWidth);
    obj->setProperty("editorHeight", editorHeight);
    obj->setProperty("activeSkin", activeSkin);
    obj->setProperty("consoleOpen", consoleOpen);
    obj->setProperty("consoleInOsWindow", consoleInOsWindow);
    obj->setProperty("qwertyNotesStandalone", qwertyNotesStandalone);
    obj->setProperty("qwertyNotesPlugin", qwertyNotesPlugin);
    obj->setProperty("keyboardNavigationStandalone", keyboardNavigationStandalone);
    obj->setProperty("keyboardNavigationPlugin", keyboardNavigationPlugin);
    obj->setProperty("manualLevel", manualLevel);
    obj->setProperty("manualViewerInOsWindow", manualViewerInOsWindow);

    return file.replaceWithText(juce::JSON::toString(juce::var(obj)));
}
