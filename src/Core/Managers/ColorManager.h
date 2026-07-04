/*
  ==============================================================================

    ColorManager.h
    Created: 26 Oct 2025 7:29:14pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <map>

//==============================================================================
/*
*/

class ColorManager
{
public:
    static ColorManager& getInstance();

    ColorManager(const ColorManager&) = delete;
    ColorManager& operator=(const ColorManager&) = delete;

    enum Type // remember to add it to .cpp and GraphicsImporter :)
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
        Color_1,
        Textfield,
        Transparent,       // alpha-0. Points a color field at this to mean "don't draw."
    };

    juce::Colour get(Type type);
    void set(Type type, juce::Colour color);

private:
    ColorManager();

    std::map<Type, juce::Colour> colorMap;
};
