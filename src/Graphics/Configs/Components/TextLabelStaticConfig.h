/*
  ==============================================================================

    TextLabelStaticConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

//==============================================================================

/**
    Visual style data for a TextLabelStaticComponent.

    Holds only shared style; the displayed string is per-instance and stays a constructor
    argument, so one config can style many labels with different text (e.g. all the tuning
    field descriptors).

    @param text          Colour of the drawn text.
    @param font          Which FontManager font the text uses.
    @param textHeight    Font height in pixels.
    @param isItalic      When true, the font is italicised.
    @param justification How the text is aligned within the component's bounds.
    @param resizes       Whether the label rescales with its parent (true) or keeps a fixed shape (false).
*/
class TextLabelStaticConfig
{
public:
    /**
        @param text          Colour of the drawn text.
        @param font          Which FontManager font the text uses.
        @param textHeight    Font height in pixels.
        @param isItalic      When true, the font is italicised.
        @param justification How the text is aligned within the component's bounds.
        @param resizes       Whether the label rescales with its parent (true) or keeps a fixed shape (false).
    */
    TextLabelStaticConfig(ColorManager::Type text, FontManager::Type font, int textHeight,
                          bool isItalic, juce::Justification justification, bool resizes)
        : text(text), font(font), textHeight(textHeight), italic(isItalic),
          justification(justification), resizable(resizes)
    {
    }

    [[nodiscard]] ColorManager::Type   getText()          const { return text; }
    [[nodiscard]] FontManager::Type    getFont()          const { return font; }
    [[nodiscard]] int                  getTextHeight()    const { return textHeight; }
    [[nodiscard]] bool                 isItalic()         const { return italic; }
    [[nodiscard]] juce::Justification  getJustification() const { return justification; }
    [[nodiscard]] bool                 isResizable()      const { return resizable; }

private:
    ColorManager::Type  text;
    FontManager::Type   font;
    int                 textHeight;
    bool                italic;
    juce::Justification justification;
    bool                resizable;
};
