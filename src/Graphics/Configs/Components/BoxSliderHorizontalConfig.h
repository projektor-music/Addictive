/*
  ==============================================================================

    BoxSliderHorizontalConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a BoxSliderHorizontalComponent (a juce::Slider drawn as a filled box;
    the value range is set by the caller, since horizontal sliders vary).

    Colour fields are StateColorType keys rather than raw ColorManager::Type values — each
    resolves (via ConfigFactory::getStateColorConfig) to a StateColorConfig carrying that role's
    base colour. These are single-state roles (BoxSliderHorizontalComponent only ever reads
    .getBase()); hover/select on their StateColorConfig entries stay std::nullopt.

    @param backgroundKey   Key for the box's fill colour behind the value bar.
    @param outlineKey      Key for the box's outline colour.
    @param valueDisplayKey Key for the value bar's fill colour.
    @param modulatable     Whether the slider shows its modulation affordance.
    @param reverseValue    Whether the value bar fills from the opposite end.
    @param dragSensitivity Pixels of drag for the full range (lower = more sensitive); Ctrl uses 4x of this for fine adjustment.
    @param resizes         Whether the slider rescales with its parent (true) or keeps a fixed shape (false).
*/
class BoxSliderHorizontalConfig
{
public:
    /**
        @param backgroundKey   Key for the box's fill colour behind the value bar.
        @param outlineKey      Key for the box's outline colour.
        @param valueDisplayKey Key for the value bar's fill colour.
        @param modulatable     Whether the slider shows its modulation affordance.
        @param reverseValue    Whether the value bar fills from the opposite end.
        @param dragSensitivity Pixels of drag for the full range (lower = more sensitive); Ctrl uses 4x of this for fine adjustment.
        @param resizes         Whether the slider rescales with its parent (true) or keeps a fixed shape (false).
    */
    BoxSliderHorizontalConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                              ConfigKeys::StateColorType valueDisplayKey,
                              bool modulatable, bool reverseValue, int dragSensitivity, bool resizes)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), valueDisplayKey(valueDisplayKey),
          modulatable(modulatable), reverseValue(reverseValue), dragSensitivity(dragSensitivity), resizable(resizes)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()   const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()      const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getValueDisplayKey() const { return valueDisplayKey; }
    [[nodiscard]] bool isModulatable()                 const { return modulatable; }
    [[nodiscard]] bool isReverseValue()                const { return reverseValue; }
    [[nodiscard]] int  getDragSensitivity()            const { return dragSensitivity; }
    [[nodiscard]] bool isResizable()                   const { return resizable; }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType valueDisplayKey;
    bool modulatable;
    bool reverseValue;
    int  dragSensitivity;
    bool resizable;
};
