/*
  ==============================================================================

    ColourManager.cpp
    Created: 26 Oct 2025 7:29:14pm
    Author:  Projektor

  ==============================================================================
*/

#include "ColourManager.h"

ColourManager::ColourManager() {
    colourMap = {
        { Background_1, juce::Colour(0xFF0D1214) },
        { Background_2, juce::Colour(0xFF0F1517) },
        { Background_3, juce::Colour(0xFF141C1F) },
        { Background_popup, juce::Colour(0xFF121C20) },
        { Text_header, juce::Colour(0xFF273840) },
        { Text_main, juce::Colour(0xFF22333C) },
        { Text_alt, juce::Colour(0xFF1C2E37) },
        { Foreground_1, juce::Colour(0xFF0B1F28) },
        { Foreground_2, juce::Colour(0xFF0E222B) },
        { Foreground_3, juce::Colour(0xFF11242D) },
        { Selected, juce::Colour(0xFF0D1214) },
        { Black, juce::Colour(0xFF000000) },
        { White, juce::Colour(0xFFFFFFFF) },
        { Colour_1, juce::Colour(0xFF1C8CC4) },
        { Textfield, juce::Colour(0xFF051923) },
    };
}

// Singleton accessor
ColourManager& ColourManager::getInstance()
{
    static ColourManager instance;
    return instance;
}

// Get font by name
juce::Colour ColourManager::get(Type type)
{
    return colourMap[type];
}

void ColourManager::set(Type type, juce::Colour color)
{
    colourMap[type] = color;
}