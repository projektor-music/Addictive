/*
  ==============================================================================

    TextLabelDraggableConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

//==============================================================================

/**
    Visual style data for a TextLabelDraggableComponent.

    Holds shared style plus the decimal precision and drag sensitivity of the value; only the
    bound parameter is per-instance and stays a constructor argument, so one config can serve
    many labels that share the same look, precision and feel.

    @param background     Background fill colour of the field.
    @param outline        Outline colour around the field.
    @param valueDisplay   Colour of the displayed value text.
    @param font           Font used for the displayed value text.
    @param decimalPlaces  Number of decimal places shown for the value.
    @param resizes        Whether the label rescales with its parent (true) or keeps a fixed shape (false).
    @param sensitivity    Value change per pixel of vertical drag.
*/
class TextLabelDraggableConfig
{
public:
    /**
        @param background     Background fill colour of the field.
        @param outline        Outline colour around the field.
        @param valueDisplay   Colour of the displayed value text.
        @param font           Font used for the displayed value text.
        @param decimalPlaces  Number of decimal places shown for the value.
        @param resizes        Whether the label rescales with its parent (true) or keeps a fixed shape (false).
        @param sensitivity    Value change per pixel of vertical drag.
    */
    TextLabelDraggableConfig(ColorManager::Type background, ColorManager::Type outline,
                             ColorManager::Type valueDisplay, FontManager::Type font,
                             int decimalPlaces, bool resizes, float sensitivity)
        : background(background), outline(outline), valueDisplay(valueDisplay), font(font),
          decimalPlaces(decimalPlaces), resizable(resizes), sensitivity(sensitivity)
    {
    }

    [[nodiscard]] ColorManager::Type getBackground()   const { return background; }
    [[nodiscard]] ColorManager::Type getOutline()      const { return outline; }
    [[nodiscard]] ColorManager::Type getValueDisplay() const { return valueDisplay; }
    [[nodiscard]] FontManager::Type  getFont()         const { return font; }
    [[nodiscard]] int  getDecimalPlaces()              const { return decimalPlaces; }
    [[nodiscard]] bool isResizable()                   const { return resizable; }
    [[nodiscard]] float getSensitivity()               const { return sensitivity; }

private:
    ColorManager::Type background;
    ColorManager::Type outline;
    ColorManager::Type valueDisplay;
    FontManager::Type  font;
    int  decimalPlaces;
    bool resizable;
    float sensitivity;
};
