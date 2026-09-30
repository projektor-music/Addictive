/*
  ==============================================================================

    ButtonTextConfig.h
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
    Visual style data for a ButtonTextComponent.

    Holds only shared style; the button's label is a per-instance value and stays a
    constructor argument, so one ButtonTextConfig can serve many buttons with different text.
    Colour fields are StateColorType keys rather than raw ColorManager::Type values — each
    resolves (via ConfigFactory::getStateColorConfig) to a StateColorConfig carrying that
    role's base/hover/select colours.

    It gained a marginKey on 2026-09-05, which every other widget config in the library already
    had. Its absence was the missing hop in an otherwise complete chain: ButtonTextComponent has
    always painted onto getBorderBounds() rather than getLocalBounds() precisely so a margin could
    be authored later, and OutputToggleButton_Margin had been registered and read by nobody since
    the day it was written, because the config had nowhere to carry it.
*/
class ButtonTextConfig
{
public:
    /**
        @param backgroundKey   Key for the fill colour's base/hover/select states.
        @param outlineKey      Key for the outline colour's base/hover/select states.
        @param textKey         Key for the label text colour's base/hover/select states.
        @param font            Font used for the label text.
        @param textHeight      MAXIMUM font height in pixels, not a fixed size. The label renders at this
                               height whenever the button's content box can hold it, and is capped to
                               that box's height when it cannot.
        @param outlineWidth    Outline stroke width in pixels.
        @param outlineRounding Corner radius of the rounded outline in pixels.
        @param latching        Whether a CLICK flips the button's latched state. False -- the default --
                               makes an ordinary momentary button, which is what a navigation tab or a
                               close button is. It gates the click only: setToggleState() still works on
                               a non-latching button, because that is an explicit call by an owner
                               rather than something a user can trigger.
        @param fixedWidth      Pixel width the button keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight     Pixel height, same rule as fixedWidth.
        @param marginKey       Key for the band OUTSIDE the button's border -- space it is given but
                               does not draw in -- or std::nullopt for none. The button's bounds still
                               cover it, so the band stays clickable; only the painted box shrinks.
                               That is how every other widget in the library treats a margin.
    */
    ButtonTextConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                      ConfigKeys::StateColorType textKey, FontManager::Type font, int textHeight,
                      float outlineWidth, float outlineRounding, bool latching = false,
                      std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                      std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), textKey(textKey), font(font), textHeight(textHeight),
          outlineWidth(outlineWidth), outlineRounding(outlineRounding), latching(latching),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), marginKey(marginKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTextKey()       const { return textKey; }
    [[nodiscard]] FontManager::Type  getFont()              const { return font; }
    [[nodiscard]] int   getTextHeight()                     const { return textHeight; }
    [[nodiscard]] float getOutlineWidth()                   const { return outlineWidth; }
    [[nodiscard]] float getOutlineRounding()                const { return outlineRounding; }
    [[nodiscard]] bool  isLatching()                        const { return latching; }
    [[nodiscard]] std::optional<int> getFixedWidth()        const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()       const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const { return marginKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const ButtonTextConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ButtonTextConfig>& describeFields()
    {
        static const FieldTable<ButtonTextConfig> table {
            Fields::member("backgroundKey", &ButtonTextConfig::backgroundKey),
            Fields::member("outlineKey", &ButtonTextConfig::outlineKey),
            Fields::member("textKey", &ButtonTextConfig::textKey),
            Fields::member("font", &ButtonTextConfig::font),
            Fields::member("textHeight", &ButtonTextConfig::textHeight, FieldBounds::nonNegative()),
            Fields::member("outlineWidth", &ButtonTextConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("outlineRounding", &ButtonTextConfig::outlineRounding),
            Fields::member("latching", &ButtonTextConfig::latching),
            Fields::member("fixedWidth", &ButtonTextConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &ButtonTextConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &ButtonTextConfig::marginKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType textKey;
    FontManager::Type  font;
    int   textHeight;
    float outlineWidth;
    float outlineRounding;

    // Behaviour rather than style, and here anyway: it is a property of the button KIND, not of an
    // instance. Every TabButton is momentary and every OutputToggleButton latches, so the config
    // that already distinguishes those kinds is where the distinction belongs.
    bool latching;

    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
};
