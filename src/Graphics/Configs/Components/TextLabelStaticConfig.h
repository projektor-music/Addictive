/*
  ==============================================================================

    TextLabelStaticConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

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
    @param fixedWidth    Pixel width the label keeps on that axis, or std::nullopt if that axis flexes.
    @param fixedHeight   Pixel height, same rule as fixedWidth.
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
        @param fixedWidth    Pixel width the label keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight   Pixel height, same rule as fixedWidth.
    */
    TextLabelStaticConfig(ConfigKeys::StateColorType textKey, FontManager::Type font, int textHeight,
                          bool isItalic, juce::Justification justification,
                          std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt)
        : textKey(textKey), font(font), textHeight(textHeight), italic(isItalic),
          justification(justification), fixedWidth(fixedWidth), fixedHeight(fixedHeight)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getTextKey()   const { return textKey; }
    [[nodiscard]] FontManager::Type    getFont()          const { return font; }
    [[nodiscard]] int                  getTextHeight()    const { return textHeight; }
    [[nodiscard]] bool                 isItalic()         const { return italic; }
    [[nodiscard]] juce::Justification  getJustification() const { return justification; }
    [[nodiscard]] std::optional<int>   getFixedWidth()    const { return fixedWidth; }
    [[nodiscard]] std::optional<int>   getFixedHeight()   const { return fixedHeight; }

private:
    ConfigKeys::StateColorType textKey;
    FontManager::Type   font;
    int                 textHeight;
    bool                italic;
    juce::Justification justification;
    std::optional<int>  fixedWidth;
    std::optional<int>  fixedHeight;
};
