/*
  ==============================================================================

    FontManager.h
    Created: 26 Oct 2025 7:29:14pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <map>
#include <memory>
#include <string>

class FontManager
{
public:
    // Access the singleton instance
    static FontManager& getInstance();

    // Deleted copy constructor & assignment
    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;

    enum Type
    {
        Main,
        Header,
        Header_italic,
        Small
    };

    const char* TypeStrings[4] = { "Main", "Header", "Header_italic", "Small" };;

    // Retrieve a font by name with optional height
    juce::Font get(Type type);
    void cleanup();

private:
    // Private constructor ensures singleton
    FontManager() = default;
    void loadFonts();

    std::map<Type, juce::Font> fonts;

};

