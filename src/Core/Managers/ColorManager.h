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

    enum Type // remember to add it to the constructor and loadFromString()'s colour-name map :)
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

    // when the pluginEditor is created it automatically loads the default skin from embedded
    // binary data (works in all build configs and when deployed because it will be embedded in
    // the actual plugin file). For user-installed custom skins, call load(juce::File) with the
    // skin path. Missing/unparseable input leaves the colour map untouched.
    bool load(const juce::File& file);
    bool loadFromString(const juce::String& jsonText);
    // Unimplemented stub -- skin-saving isn't built yet.
    bool save(const juce::File& file);

private:
    ColorManager();

    bool applyGraphicsObject(const juce::var& data);

    std::map<Type, juce::Colour> colorMap;
};
