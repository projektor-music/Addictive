/*
  ==============================================================================

    ColourManager.h
    Created: 26 Oct 2025 7:29:14pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <map>
#include <memory>
#include <string>

class ColourManager
{
public:
    // Access the singleton instance
    static ColourManager& getInstance();

    // Deleted copy constructor & assignment
    ColourManager(const ColourManager&) = delete;
    ColourManager& operator=(const ColourManager&) = delete;

    enum Type //remember to add it to .cpp and the GraphicsImporter :)
    {
        Background_1,
        Background_2,
        Background_3,
        Background_popup,
        Text_header,
        Text_main,
        Text_alt,
        Foreground_1,
        Foreground_2,
        Foreground_3,
        Selected,
        Black,
        White,
        Colour_1,
        Textfield
    };

    // Retrieve a font by name with optional height
    juce::Colour get(Type type);
    void set(Type type, juce::Colour color);

private:
    // Private constructor ensures singleton
    ColourManager();

    std::map<Type, juce::Colour> colourMap;

};

