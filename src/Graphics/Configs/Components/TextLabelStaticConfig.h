/*
  ==============================================================================

    TextLabelStaticConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a TextLabelStaticComponent.

    Holds only shared style; the displayed string is per-instance and stays a constructor
    argument, so one config can style many labels with different text (e.g. all the tuning
    field descriptors). textKey is a StateColorType key rather than a raw ColorManager::Type
    value — it resolves (via ConfigFactory::getStateColorConfig) to a StateColorConfig carrying
    this role's base colour. This is a single-state role (TextLabelStaticComponent only ever
    reads .getBase()); hover/select on its StateColorConfig entry stay std::nullopt.

    @param textKey       Key for the drawn text colour.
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
        @param textKey       Key for the drawn text colour.
        @param font          Which FontManager font the text uses.
        @param textHeight    Font height in pixels.
        @param isItalic      When true, the font is italicised.
        @param justification How the text is aligned within the component's bounds.
        @param resizes       Whether the label rescales with its parent (true) or keeps a fixed shape (false).
    */
    TextLabelStaticConfig(ConfigKeys::StateColorType textKey, FontManager::Type font, int textHeight,
                          bool isItalic, juce::Justification justification, bool resizes)
        : textKey(textKey), font(font), textHeight(textHeight), italic(isItalic),
          justification(justification), resizable(resizes)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getTextKey()   const { return textKey; }
    [[nodiscard]] FontManager::Type    getFont()          const { return font; }
    [[nodiscard]] int                  getTextHeight()    const { return textHeight; }
    [[nodiscard]] bool                 isItalic()         const { return italic; }
    [[nodiscard]] juce::Justification  getJustification() const { return justification; }
    [[nodiscard]] bool                 isResizable()      const { return resizable; }

private:
    ConfigKeys::StateColorType textKey;
    FontManager::Type   font;
    int                 textHeight;
    bool                italic;
    juce::Justification justification;
    bool                resizable;
};
