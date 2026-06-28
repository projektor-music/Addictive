/*
  ==============================================================================

    ButtonConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/ColorManager.h"

//==============================================================================

/**
    Visual style data for a ButtonComponent.

    Holds only shared style; the button's label is a per-instance value and stays a
    constructor argument, so one ButtonConfig can serve many buttons with different text.

    @param background        Base fill colour.
    @param backgroundHover   Fill colour while hovered.
    @param backgroundClicked Fill colour while pressed.
    @param outline           Base outline colour.
    @param outlineHover      Outline colour while hovered.
    @param outlineClicked    Outline colour while pressed.
    @param text              Label text colour.
    @param outlineWidth      Outline stroke width in pixels.
    @param outlineRounding   Corner radius of the rounded outline in pixels.
    @param resizes           Whether the button rescales with its parent (true) or keeps a fixed shape (false).
*/
class ButtonConfig
{
public:
    /**
        @param background        Base fill colour.
        @param backgroundHover   Fill colour while hovered.
        @param backgroundClicked Fill colour while pressed.
        @param outline           Base outline colour.
        @param outlineHover      Outline colour while hovered.
        @param outlineClicked    Outline colour while pressed.
        @param text              Label text colour.
        @param outlineWidth      Outline stroke width in pixels.
        @param outlineRounding   Corner radius of the rounded outline in pixels.
        @param resizes           Whether the button rescales with its parent (true) or keeps a fixed shape (false).
    */
    ButtonConfig(ColorManager::Type background, ColorManager::Type backgroundHover, ColorManager::Type backgroundClicked,
                 ColorManager::Type outline, ColorManager::Type outlineHover, ColorManager::Type outlineClicked,
                 ColorManager::Type text, float outlineWidth, float outlineRounding, bool resizes);
    ~ButtonConfig();

    [[nodiscard]] ColorManager::Type getBackground()        const { return background; }
    [[nodiscard]] ColorManager::Type getBackgroundHover()   const { return backgroundHover; }
    [[nodiscard]] ColorManager::Type getBackgroundClicked() const { return backgroundClicked; }
    [[nodiscard]] ColorManager::Type getOutline()           const { return outline; }
    [[nodiscard]] ColorManager::Type getOutlineHover()      const { return outlineHover; }
    [[nodiscard]] ColorManager::Type getOutlineClicked()    const { return outlineClicked; }
    [[nodiscard]] ColorManager::Type getText()              const { return text; }
    [[nodiscard]] float getOutlineWidth()                   const { return outlineWidth; }
    [[nodiscard]] float getOutlineRounding()                const { return outlineRounding; }
    [[nodiscard]] bool  isResizable()                       const { return resizable; }

private:
    ColorManager::Type background;
    ColorManager::Type backgroundHover;
    ColorManager::Type backgroundClicked;
    ColorManager::Type outline;
    ColorManager::Type outlineHover;
    ColorManager::Type outlineClicked;
    ColorManager::Type text;
    float outlineWidth;
    float outlineRounding;
    bool  resizable;
};
