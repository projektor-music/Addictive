/*
  ==============================================================================
    GraphicsImporter.cpp
    Created: 27 Oct 2025 8:27:45pm
    Author:  Projektor
  ==============================================================================
*/
#include "GraphicsImporter.h"

//==============================================================================

// when the pluginEditor is created it automatically load the default skin from embedded binary data.
// (works in all build configs and when deployed because it will be embedded in the actual plugin file)
// For user-installed custom skins, call GraphicsImporter::load(juce::File) with the skin path.
bool GraphicsImporter::loadFromString(const juce::String& jsonText)
{
    juce::var data = juce::JSON::parse(jsonText);

    if (!data.isObject())
    {
        juce::Logger::writeToLog("GraphicsImporter: Could not parse JSON");
        return false;
    }

    juce::var graphics = data["Graphics"];
    if (!graphics.isObject())
    {
        juce::Logger::writeToLog("GraphicsImporter: Missing 'Graphics' section");
        return false;
    }

    juce::var colours = graphics["Colours"];
    if (!colours.isObject())
    {
        juce::Logger::writeToLog("GraphicsImporter: Missing 'Colours' section");
        return false;
    }

    static const std::unordered_map<std::string, ColorManager::Type> stringToColourType = {
        {"Background_1",    ColorManager::Background_1},
        {"Background_2",    ColorManager::Background_2},
        {"Background_3",    ColorManager::Background_3},
        {"Background_popup",ColorManager::Background_popup},
        {"Text_header",     ColorManager::Text_header},
        {"Text_main",       ColorManager::Text_main},
        {"Text_alt",        ColorManager::Text_alt},
        {"Foreground_1",    ColorManager::Foreground_1},
        {"Foreground_2",    ColorManager::Foreground_2},
        {"Foreground_3",    ColorManager::Foreground_3},
        {"Selected",        ColorManager::Selected},
        {"Black",           ColorManager::Black},
        {"White",           ColorManager::White},
        {"Color_1",        ColorManager::Color_1},
        {"Textfield",       ColorManager::Textfield}
    };

    auto* colourObject = colours.getDynamicObject();
    if (colourObject == nullptr)
    {
        juce::Logger::writeToLog("GraphicsImporter: 'Colours' is not a valid object");
        return false;
    }

    for (auto& property : colourObject->getProperties())
    {
        juce::String typeName = property.name.toString();
        juce::String hex = property.value.toString();

        if (hex.length() < 6)
        {
            DBG("GraphicsImporter: Invalid hex length for: " << typeName);
            continue;
        }

        int red   = hex.substring(0, 2).getHexValue32();
        int green = hex.substring(2, 4).getHexValue32();
        int blue  = hex.substring(4, 6).getHexValue32();

        auto it = stringToColourType.find(typeName.toStdString());
        if (it != stringToColourType.end())
            ColorManager::getInstance().set(it->second, juce::Colour(red, green, blue));
    }

    return true;
}

bool GraphicsImporter::load(juce::File file)
{
    if (!file.existsAsFile())
    {
        juce::Logger::writeToLog("GraphicsImporter: File does not exist: " + file.getFullPathName());
        return false;
    }
    if (file.getSize() == 0)
    {
        juce::Logger::writeToLog("GraphicsImporter: File is empty: " + file.getFileName());
        return false;
    }

    return loadFromString(file.loadFileAsString());
}

bool GraphicsImporter::save(const juce::String& filePath)
{
    return true;
}