/*
  ==============================================================================

    ColorManager.cpp
    Created: 26 Oct 2025 7:29:14pm
    Author:  Projektor

  ==============================================================================
*/

#include "ColorManager.h"

#include "Core/FileHandling/JsonFileLoader.h"
#include "Core/Reflection/EnumNames.h"

//==============================================================================

ColorManager::ColorManager() {
    colorMap = {
        { Background_1,    juce::Colour(0xFF0D1214)   },
        { Background_2,    juce::Colour(0xFF0F1517)   },
        { Background_3,    juce::Colour(0xFF141C1F)   },
        { Background_popup,juce::Colour(0xFF121C20)   },
        { Text_header,     juce::Colour(0xFF273840)   },
        { Text_main,       juce::Colour(0xFF22333C)   },
        { Text_alt,        juce::Colour(0xFF1C2E37)   },
        { Foreground_1,    juce::Colour(0xFF0B1F28)   },
        { Foreground_2,    juce::Colour(0xFF0E222B)   },
        { Foreground_3,    juce::Colour(0xFF11242D)   },
        { Selected,        juce::Colour(0xFF0D1214)   },
        { Black,           juce::Colour(0xFF000000)   },
        { White,           juce::Colour(0xFFFFFFFF)   },
        { Color_1,         juce::Colour(0xFF1C8CC4)   },
        { Color_2,         juce::Colour(0xFF1E50A0)   },
        { Textfield,       juce::Colour(0xFF051923)   },
        { Transparent,     juce::Colours::transparentBlack },
    };
}

ColorManager& ColorManager::getInstance()
{
    static ColorManager instance;
    return instance;
}

juce::Colour ColorManager::get(Type type)
{
    return colorMap[type];
}

void ColorManager::set(Type type, juce::Colour color)
{
    colorMap[type] = color;
}

bool ColorManager::applyGraphicsObject(const juce::var& data)
{
    juce::var graphics = data["Graphics"];
    if (!graphics.isObject())
    {
        juce::Logger::writeToLog("ColorManager: Missing 'Graphics' section");
        return false;
    }

    juce::var colours = graphics["Colours"];
    if (!colours.isObject())
    {
        juce::Logger::writeToLog("ColorManager: Missing 'Colours' section");
        return false;
    }

    auto* colourObject = colours.getDynamicObject();
    if (colourObject == nullptr)
    {
        juce::Logger::writeToLog("ColorManager: 'Colours' is not a valid object");
        return false;
    }

    for (auto& property : colourObject->getProperties())
    {
        juce::String typeName = property.name.toString();
        juce::String hex = property.value.toString();

        if (hex.length() < 6)
        {
            DBG("ColorManager: Invalid hex length for: " << typeName);
            continue;
        }

        int red   = hex.substring(0, 2).getHexValue32();
        int green = hex.substring(2, 4).getHexValue32();
        int blue  = hex.substring(4, 6).getHexValue32();

        // Transparent means "don't draw" rather than a colour, so no skin may point a role at it.
        const auto type = EnumNames::fromString<ColorManager::Type>(typeName);
        if (type.has_value() && *type != ColorManager::Transparent)
            set(*type, juce::Colour(red, green, blue));
    }

    return true;
}

bool ColorManager::loadFromString(const juce::String& jsonText)
{
    auto data = JsonFileLoader::parseObject(jsonText);
    if (!data.has_value())
    {
        juce::Logger::writeToLog("ColorManager: Could not parse JSON");
        return false;
    }

    return applyGraphicsObject(*data);
}

bool ColorManager::load(const juce::File& file)
{
    auto data = JsonFileLoader::loadObject(file);
    if (!data.has_value())
    {
        juce::Logger::writeToLog("ColorManager: File does not exist, is empty, or could not be parsed: "
                                  + file.getFullPathName());
        return false;
    }

    return applyGraphicsObject(*data);
}

bool ColorManager::save(const juce::File& file)
{
    return true;
}
