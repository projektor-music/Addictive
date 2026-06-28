/*
  ==============================================================================

    HeaderConfig.cpp
    Created: 27 Jun 2026 10:27:19am
    Author:  projektor-music

  ==============================================================================
*/

#include "HeaderConfig.h"

//==============================================================================

HeaderConfig::HeaderConfig(juce::String name, ColorManager::Type header, ColorManager::Type outlineMain, ColorManager::Type outlineAccent,
    bool hasClose, bool hasMinimize, bool isItalic, int textHeight, int textOffset, ButtonConfig buttonConfig, bool resizes)
        : name(name), header(header), outlineMain(outlineMain), outlineAccent(outlineAccent), close(hasClose),
          minimize(hasMinimize), italic(isItalic), textHeight(textHeight), textOffset(textOffset),
          buttonConfig(std::move(buttonConfig)), resizable(resizes)
{
}

HeaderConfig::~HeaderConfig()
{
}
