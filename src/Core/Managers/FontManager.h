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

//==============================================================================
/*
*/

class FontManager
{
public:
    static FontManager& getInstance();

    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;

    enum Type
    {
        Main,
        Header,
        Header_italic,
        Small,
        Icon
    };

    const char* TypeStrings[5] = { "Main", "Header", "Header_italic", "Small", "Icon" };;

    juce::Font get(Type type);
    void cleanup();

private:
    FontManager() = default;
    void loadFonts();

    std::map<Type, juce::Font> fonts;

};

