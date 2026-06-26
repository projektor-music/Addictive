/*
  ==============================================================================
    GraphicsImporter.cpp
    Created: 27 Oct 2025 8:27:45pm
    Author:  Projektor
  ==============================================================================
*/
#include "GraphicsImporter.h"


bool GraphicsImporter::load(juce::File file)
{
    if (!file.existsAsFile())
    {
        juce::Logger::writeToLog("GraphicsImporter: File does not exist!");
        return false;
    }
    if (file.getSize() == 0)
    {
        juce::Logger::writeToLog("GraphicsImporter: File is empty: " + file.getFileName());
        return false;
    }

    juce::String jsonText = file.loadFileAsString();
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

    std::unordered_map<std::string, ColourManager::Type> stringToColourType = {
        {"Background_1",    ColourManager::Background_1},
        {"Background_2",    ColourManager::Background_2},
        {"Background_3",    ColourManager::Background_3},
        {"Background_popup",ColourManager::Background_popup},
        {"Text_header",     ColourManager::Text_header},
        {"Text_main",       ColourManager::Text_main},
        {"Text_alt",        ColourManager::Text_alt},
        {"Foreground_1",    ColourManager::Foreground_1},
        {"Foreground_2",    ColourManager::Foreground_2},
        {"Foreground_3",    ColourManager::Foreground_3},
        {"Selected",        ColourManager::Selected},
        {"Black",           ColourManager::Black},
        {"White",           ColourManager::White},
        {"Colour_1",        ColourManager::Colour_1},
        {"Textfield",       ColourManager::Textfield}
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

        int red = hex.substring(0, 2).getHexValue32();
        int green = hex.substring(2, 4).getHexValue32();
        int blue = hex.substring(4, 6).getHexValue32();

        auto it = stringToColourType.find(typeName.toStdString());
        if (it != stringToColourType.end())
        {
            ColourManager::getInstance().set(it->second, juce::Colour(red, green, blue));
            DBG("GraphicsImporter: Set Colour: " << typeName << " to: " << hex);
        }
        else
        {
            DBG("GraphicsImporter: Ignored Colour: " << typeName);
        }
    }

    return true;
}

bool GraphicsImporter::save(const juce::String& filePath)
{
    return true;
}