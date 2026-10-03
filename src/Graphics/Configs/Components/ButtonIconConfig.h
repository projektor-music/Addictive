/*
  ==============================================================================

    ButtonIconConfig.h
    Created: 1 Jul 2026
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
    Visual style data for a ButtonIconComponent.

    Mirrors ButtonTextConfig field-for-field, swapping the label text color states for icon
    glyph color states. Holds only shared style; the button's icon glyph is a per-instance value
    and stays a constructor argument, so one ButtonIconConfig can serve many buttons with
    different icons (e.g. the preset browser's back/forward/menu buttons). Colour fields are
    StateColorType keys rather than raw ColorManager::Type values — each resolves (via
    ConfigFactory::getStateColorConfig) to a StateColorConfig carrying that role's
    base/hover/select colours.
*/
class ButtonIconConfig
{
public:
    /**
        @param backgroundKey   Key for the fill colour's base/hover/select states.
        @param outlineKey      Key for the outline colour's base/hover/select states.
        @param iconKey         Key for the icon glyph colour's base/hover/select states.
        @param font            Icon font the glyph is drawn with (FontManager::Icon).
        @param textHeight      MAXIMUM glyph height in pixels, not a fixed size. The icon renders at this
                               height whenever the button's content box can hold it, and is capped to
                               that box's height when it cannot.
        @param outlineWidth    Outline stroke width in pixels.
        @param outlineRounding Corner radius of the rounded outline in pixels.
        @param fixedWidth      Pixel width the button keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight     Pixel height, same rule as fixedWidth.
        @param marginKey       Key for the button's margin -- the band outside its border, which its
                               parent's layout leaves empty around it -- or std::nullopt for none.
        @param latching        Whether a click flips the button's latched state; false makes an ordinary
                               momentary button, and setToggleState() works either way.
    */
    ButtonIconConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                      ConfigKeys::StateColorType iconKey, FontManager::Type font, int textHeight,
                      float outlineWidth, float outlineRounding,
                      std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                      std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                      bool latching = false)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), iconKey(iconKey), font(font), textHeight(textHeight),
          outlineWidth(outlineWidth), outlineRounding(outlineRounding), fixedWidth(fixedWidth), fixedHeight(fixedHeight),
          marginKey(marginKey), latching(latching)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getIconKey()       const { return iconKey; }
    [[nodiscard]] FontManager::Type  getFont()              const { return font; }
    [[nodiscard]] int   getTextHeight()                     const { return textHeight; }
    [[nodiscard]] float getOutlineWidth()                   const { return outlineWidth; }
    [[nodiscard]] float getOutlineRounding()                const { return outlineRounding; }
    [[nodiscard]] std::optional<int> getFixedWidth()        const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()       const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const { return marginKey; }
    [[nodiscard]] bool  isLatching()                        const { return latching; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const ButtonIconConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ButtonIconConfig>& describeFields()
    {
        static const FieldTable<ButtonIconConfig> table {
            Fields::member("backgroundKey", &ButtonIconConfig::backgroundKey),
            Fields::member("outlineKey", &ButtonIconConfig::outlineKey),
            Fields::member("iconKey", &ButtonIconConfig::iconKey),
            Fields::member("font", &ButtonIconConfig::font),
            Fields::member("textHeight", &ButtonIconConfig::textHeight, FieldBounds::nonNegative()),
            Fields::member("outlineWidth", &ButtonIconConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("outlineRounding", &ButtonIconConfig::outlineRounding),
            Fields::member("fixedWidth", &ButtonIconConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &ButtonIconConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &ButtonIconConfig::marginKey),
            Fields::member("latching", &ButtonIconConfig::latching),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType iconKey;
    FontManager::Type  font;
    int   textHeight;
    float outlineWidth;
    float outlineRounding;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    bool latching;
};
