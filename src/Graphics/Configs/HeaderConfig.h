/*
  ==============================================================================

    HeaderConfig.h
    Created: 27 Jun 2026 10:27:19am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/ColorManager.h"

//==============================================================================

class HeaderConfig
{
public:
    HeaderConfig(juce::String name, ColorManager::Type header, ColorManager::Type outlineMain, ColorManager::Type outlineAccent,
    bool hasClose, bool hasMinimize, bool isItalic, int textHeight, int textOffset);
    ~HeaderConfig();

    [[nodiscard]] juce::String getName()                    const { return name; }
    [[nodiscard]] ColorManager::Type getHeader()            const { return header; }
    [[nodiscard]] ColorManager::Type getOutlineMain()       const { return outlineMain; }
    [[nodiscard]] ColorManager::Type getOutlineAccent()     const { return outlineAccent; }
    [[nodiscard]] bool hasClose()                           const { return close; }
    [[nodiscard]] bool hasMinimize()                        const { return minimize; }
    [[nodiscard]] bool isItalic()                           const { return italic; }
    [[nodiscard]] int  getTextHeight()                      const { return textHeight; }
    [[nodiscard]] int  getTextOffset()                      const { return textOffset; }

private:
    juce::String name;
    ColorManager::Type header;
    ColorManager::Type outlineMain;
    ColorManager::Type outlineAccent;
    bool close;
    bool minimize;
    bool italic;
    int textHeight;
    int textOffset;
};
