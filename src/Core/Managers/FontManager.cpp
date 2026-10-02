/*
  ==============================================================================

    FontManager.cpp
    Created: 26 Oct 2025 7:29:14pm
    Author:  Projektor

  ==============================================================================
*/

#include "FontManager.h"

//==============================================================================

FontManager& FontManager::getInstance()
{
    static FontManager instance;
    return instance;
}

juce::Font FontManager::get(Type type)
{
    if (fonts.empty())
        loadFonts();
    return fonts[type];
}

void FontManager::loadFonts()
{
    fonts[Main] = juce::Font(juce::FontOptions(juce::Typeface::createSystemTypefaceFor(BinaryData::Main_otf, BinaryData::Main_otfSize)));
    fonts[Header] = juce::Font(juce::FontOptions(juce::Typeface::createSystemTypefaceFor(BinaryData::Header_otf, BinaryData::Header_otfSize)));
    fonts[Header_italic] = juce::Font(juce::FontOptions(juce::Typeface::createSystemTypefaceFor(BinaryData::HeaderItalic_otf, BinaryData::HeaderItalic_otfSize)));
    fonts[Small] = juce::Font(juce::FontOptions(juce::Typeface::createSystemTypefaceFor(BinaryData::Small_otf, BinaryData::Small_otfSize)));
    fonts[Icon] = juce::Font(juce::FontOptions(juce::Typeface::createSystemTypefaceFor(BinaryData::Icon_otf, BinaryData::Icon_otfSize)));
    fonts[Mono] = juce::Font(juce::FontOptions(juce::Typeface::createSystemTypefaceFor(BinaryData::Mono_ttf, BinaryData::Mono_ttfSize)));
}

void FontManager::cleanup() { 
    fonts.clear(); 
}