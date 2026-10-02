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
    editorWidth = static_cast<int>(data->getProperty("editorWidth", editorWidth));
    editorHeight = static_cast<int>(data->getProperty("editorHeight", editorHeight));
    activeSkin = data->getProperty("activeSkin", activeSkin).toString();
    consoleOpen = static_cast<bool>(data->getProperty("consoleOpen", consoleOpen));
    consoleInOsWindow = static_cast<bool>(data->getProperty("consoleInOsWindow", consoleInOsWindow));

    return true;
}

bool UserSettingsManager::save(const juce::File& file) const
{
    // A fresh install has no settings folder yet -- create it rather than requiring every caller
    // to know that. No-op (and harmless) if the folder already exists.
    file.getParentDirectory().createDirectory();

    auto* obj = new juce::DynamicObject();
    obj->setProperty("oversamplingFactor", oversamplingFactor);
    obj->setProperty("editorWidth", editorWidth);
    obj->setProperty("editorHeight", editorHeight);
    obj->setProperty("activeSkin", activeSkin);
    obj->setProperty("consoleOpen", consoleOpen);
    obj->setProperty("consoleInOsWindow", consoleInOsWindow);

    return file.replaceWithText(juce::JSON::toString(juce::var(obj)));
}
