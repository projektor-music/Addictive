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

    @param backgroundKey    Key for the field's background fill colour.
    @param outlineKey       Key for the field's outline colour.
    @param valueDisplayKey  Key for the displayed value text colour.
    @param font             Font used for the displayed value text.
    @param decimalPlaces    Number of decimal places shown for the value.
    @param sensitivity      Value change per pixel of vertical drag.
    @param fixedWidth       Pixel width the label keeps on that axis, or std::nullopt if that axis flexes.
    @param fixedHeight      Pixel height, same rule as fixedWidth.
*/
class TextLabelDraggableConfig
{
public:
    /**
        @param backgroundKey    Key for the field's background fill colour.
        @param outlineKey       Key for the field's outline colour.
        @param valueDisplayKey  Key for the displayed value text colour.
        @param font             Font used for the displayed value text.
        @param decimalPlaces    Number of decimal places shown for the value.
        @param sensitivity      Value change per pixel of vertical drag.
        @param fixedWidth       Pixel width the label keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight      Pixel height, same rule as fixedWidth.
    */
    TextLabelDraggableConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                             ConfigKeys::StateColorType valueDisplayKey, FontManager::Type font,
                             int decimalPlaces, float sensitivity,
                             std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), valueDisplayKey(valueDisplayKey), font(font),
          decimalPlaces(decimalPlaces), sensitivity(sensitivity), fixedWidth(fixedWidth), fixedHeight(fixedHeight)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()   const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()      const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getValueDisplayKey() const { return valueDisplayKey; }
    [[nodiscard]] FontManager::Type  getFont()         const { return font; }
    [[nodiscard]] int  getDecimalPlaces()              const { return decimalPlaces; }
    [[nodiscard]] float getSensitivity()               const { return sensitivity; }
    [[nodiscard]] std::optional<int> getFixedWidth()   const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()  const { return fixedHeight; }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType valueDisplayKey;
    FontManager::Type  font;
    int  decimalPlaces;
    float sensitivity;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
};
