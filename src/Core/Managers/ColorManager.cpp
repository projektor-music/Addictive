/*
  ==============================================================================

    ColorManager.cpp
    Created: 26 Oct 2025 7:29:14pm
    Author:  Projektor

  ==============================================================================
*/

#include "ColorManager.h"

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
