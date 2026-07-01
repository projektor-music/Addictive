/*
  ==============================================================================

    BoxSliderVerticalConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/ColorManager.h"

//==============================================================================

/**
    Visual style data for a BoxSliderVerticalComponent (a vertical 0..1 juce::Slider drawn as a filled box).

    @param background      Fill colour of the box behind the value bar.
    @param outline         Outline colour around the box.
    @param valueDisplay    Fill colour of the value bar.
    @param modulatable     Whether the slider shows its modulation affordance.
    @param reverseValue    Whether the value bar fills from the opposite end.
    @param dragSensitivity Pixels of drag for the full range (lower = more sensitive); Ctrl uses 4x of this for fine adjustment.
    @param resizes         Whether the slider rescales with its parent (true) or keeps a fixed shape (false).
*/
class BoxSliderVerticalConfig
{
public:
    /**
        @param background      Fill colour of the box behind the value bar.
        @param outline         Outline colour around the box.
        @param valueDisplay    Fill colour of the value bar.
        @param modulatable     Whether the slider shows its modulation affordance.
        @param reverseValue    Whether the value bar fills from the opposite end.
        @param dragSensitivity Pixels of drag for the full range (lower = more sensitive); Ctrl uses 4x of this for fine adjustment.
        @param resizes         Whether the slider rescales with its parent (true) or keeps a fixed shape (false).
    */
    BoxSliderVerticalConfig(ColorManager::Type background, ColorManager::Type outline, ColorManager::Type valueDisplay,
                            bool modulatable, bool reverseValue, int dragSensitivity, bool resizes)
        : background(background), outline(outline), valueDisplay(valueDisplay),
          modulatable(modulatable), reverseValue(reverseValue), dragSensitivity(dragSensitivity), resizable(resizes)
    {
    }

    [[nodiscard]] ColorManager::Type getBackground()   const { return background; }
    [[nodiscard]] ColorManager::Type getOutline()      const { return outline; }
    [[nodiscard]] ColorManager::Type getValueDisplay() const { return valueDisplay; }
    [[nodiscard]] bool isModulatable()                 const { return modulatable; }
    [[nodiscard]] bool isReverseValue()                const { return reverseValue; }
    [[nodiscard]] int  getDragSensitivity()            const { return dragSensitivity; }
    [[nodiscard]] bool isResizable()                   const { return resizable; }

private:
    ColorManager::Type background;
    ColorManager::Type outline;
    ColorManager::Type valueDisplay;
    bool modulatable;
    bool reverseValue;
    int  dragSensitivity;
    bool resizable;
};
