/*
  ==============================================================================

    TextLabelDraggableConfig.h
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
    Visual style data for a TextLabelDraggableComponent.

    Holds shared style plus the decimal precision and drag sensitivity of the value; only the
    bound parameter is per-instance and stays a constructor argument, so one config can serve
    many labels that share the same look, precision and feel. Colour fields are StateColorType
    keys rather than raw ColorManager::Type values — each resolves (via
    ConfigFactory::getStateColorConfig) to a StateColorConfig carrying that role's base colour.
    These are single-state roles (TextLabelDraggableComponent only ever reads .getBase());
    hover/select on their StateColorConfig entries stay std::nullopt.
*/
class TextLabelDraggableConfig
{
public:
    /**
        @param backgroundKey    Key for the field's background fill colour.
        @param outlineKey       Key for the field's outline colour.
        @param valueDisplayKey  Key for the displayed value text colour.
        @param font             Font used for the displayed value text.
        @param textHeight       MAXIMUM font height in pixels, not a fixed size. The value renders at
                                this height whenever the field's content box can hold it, and is capped
                                to that box's height when it cannot.
        @param outlineWidth     Outline stroke width in pixels.
        @param decimalPlaces    Number of decimal places shown for the value.
        @param sensitivity      Value change per pixel of vertical drag.
        @param fixedWidth       Pixel width the label keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight      Pixel height, same rule as fixedWidth.
        @param marginKey        Key for the field's margin -- the band outside its border, which its
                                parent's layout leaves empty around it -- or std::nullopt for none.
    */
    TextLabelDraggableConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                             ConfigKeys::StateColorType valueDisplayKey, FontManager::Type font, int textHeight,
                             float outlineWidth, int decimalPlaces, float sensitivity,
                             std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                             std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), valueDisplayKey(valueDisplayKey), font(font),
          textHeight(textHeight), outlineWidth(outlineWidth), decimalPlaces(decimalPlaces), sensitivity(sensitivity),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), marginKey(marginKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()   const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()      const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getValueDisplayKey() const { return valueDisplayKey; }
    [[nodiscard]] FontManager::Type  getFont()         const { return font; }
    [[nodiscard]] int  getTextHeight()                 const { return textHeight; }
    [[nodiscard]] float getOutlineWidth()              const { return outlineWidth; }
    [[nodiscard]] int  getDecimalPlaces()              const { return decimalPlaces; }
    [[nodiscard]] float getSensitivity()               const { return sensitivity; }
    [[nodiscard]] std::optional<int> getFixedWidth()   const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()  const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const { return marginKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const TextLabelDraggableConfig&) const = default;

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType valueDisplayKey;
    FontManager::Type  font;
    int  textHeight;
    float outlineWidth;
    int  decimalPlaces;
    float sensitivity;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
};
