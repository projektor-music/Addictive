/*
  ==============================================================================

    TextLabelStaticConfig.h
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Visual style data for a TextLabelStaticComponent.

    Holds only shared style; the displayed string is per-instance and stays a constructor
    argument, so one config can style many labels with different text (e.g. all the tuning
    field descriptors). textKey is a StateColorType key rather than a raw ColorManager::Type
    value — it resolves (via ConfigFactory::getStateColorConfig) to a StateColorConfig carrying
    this role's base colour. This is a single-state role (TextLabelStaticComponent only ever
    reads .getBase()); hover/select on its StateColorConfig entry stay std::nullopt.
*/
class TextLabelStaticConfig
{
public:
    /**
        @param textKey       Key for the drawn text colour.
        @param font          Which FontManager font the text uses.
        @param textHeight    MAXIMUM font height in pixels, not a fixed size. The text renders at this
                             height whenever the label's content box can hold it, and is capped to that
                             box's height when it cannot.
        @param isItalic      When true, the font is italicised.
        @param justification How the text is aligned within the component's bounds.
        @param fixedWidth    Pixel width the label keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight   Pixel height, same rule as fixedWidth.
        @param marginKey     Key for the label's margin -- the band outside its border, which its
                             parent's layout leaves empty around it -- or std::nullopt for none.
        @param maxLines      How many lines the text may wrap onto before it is fitted horizontally.
    */
    TextLabelStaticConfig(ConfigKeys::StateColorType textKey, FontManager::Type font, int textHeight,
                          bool isItalic, juce::Justification justification,
                          std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                          std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt, int maxLines = 1)
        : textKey(textKey), font(font), textHeight(textHeight), italic(isItalic),
          justification(justification), fixedWidth(fixedWidth), fixedHeight(fixedHeight), marginKey(marginKey),
          maxLines(maxLines)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getTextKey()   const { return textKey; }
    [[nodiscard]] FontManager::Type    getFont()          const { return font; }
    [[nodiscard]] int                  getTextHeight()    const { return textHeight; }
    [[nodiscard]] bool                 isItalic()         const { return italic; }
    [[nodiscard]] juce::Justification  getJustification() const { return justification; }
    [[nodiscard]] std::optional<int>   getFixedWidth()    const { return fixedWidth; }
    [[nodiscard]] std::optional<int>   getFixedHeight()   const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const { return marginKey; }
    [[nodiscard]] int                  getMaxLines()      const { return maxLines; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const TextLabelStaticConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<TextLabelStaticConfig>& describeFields()
    {
        static const FieldTable<TextLabelStaticConfig> table {
            Fields::member("textKey", &TextLabelStaticConfig::textKey),
            Fields::member("font", &TextLabelStaticConfig::font),
            Fields::member("textHeight", &TextLabelStaticConfig::textHeight, FieldBounds::nonNegative()),
            Fields::member("italic", &TextLabelStaticConfig::italic),
            Fields::member("justification", &TextLabelStaticConfig::justification),
            Fields::member("fixedWidth", &TextLabelStaticConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &TextLabelStaticConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &TextLabelStaticConfig::marginKey),
            Fields::member("maxLines", &TextLabelStaticConfig::maxLines, FieldBounds { 1.0, 4.0 }),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType textKey;
    FontManager::Type   font;
    int                 textHeight;
    bool                italic;
    juce::Justification justification;
    std::optional<int>  fixedWidth;
    std::optional<int>  fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    int                 maxLines;
};
