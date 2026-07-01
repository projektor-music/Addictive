/*
  ==============================================================================

    ButtonTextConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

//==============================================================================

/**
    Visual style data for a ButtonTextComponent.

    Holds only shared style; the button's label is a per-instance value and stays a
    constructor argument, so one ButtonTextConfig can serve many buttons with different text.

    @param background        Base fill color.
    @param backgroundHover   Fill color while hovered.
    @param backgroundClicked Fill color while pressed.
    @param outline           Base outline color.
    @param outlineHover      Outline color while hovered.
    @param outlineClicked    Outline color while pressed.
    @param text              Label text color.
    @param textHover         Label text color while hovered.
    @param textClicked       Label text color while pressed.
    @param font              Font used for the label text.
    @param outlineWidth      Outline stroke width in pixels.
    @param outlineRounding   Corner radius of the rounded outline in pixels.
    @param resizes           Whether the button rescales with its parent (true) or keeps a fixed shape (false).
*/
class ButtonTextConfig
{
public:
    /**
        @param background        Base fill color.
        @param backgroundHover   Fill color while hovered.
        @param backgroundClicked Fill color while pressed.
        @param outline           Base outline color.
        @param outlineHover      Outline color while hovered.
        @param outlineClicked    Outline color while pressed.
        @param text              Label text color.
        @param textHover         Label text color while hovered.
        @param textClicked       Label text color while pressed.
        @param font              Font used for the label text.
        @param outlineWidth      Outline stroke width in pixels.
        @param outlineRounding   Corner radius of the rounded outline in pixels.
        @param resizes           Whether the button rescales with its parent (true) or keeps a fixed shape (false).
    */
    ButtonTextConfig(ColorManager::Type background, ColorManager::Type backgroundHover, ColorManager::Type backgroundClicked,
                 ColorManager::Type outline, ColorManager::Type outlineHover, ColorManager::Type outlineClicked,
                 ColorManager::Type text, ColorManager::Type textHover, ColorManager::Type textClicked,
                 FontManager::Type font, float outlineWidth, float outlineRounding, bool resizes)
        : background(background), backgroundHover(backgroundHover), backgroundClicked(backgroundClicked),
          outline(outline), outlineHover(outlineHover), outlineClicked(outlineClicked),
          text(text), textHover(textHover), textClicked(textClicked), font(font),
          outlineWidth(outlineWidth), outlineRounding(outlineRounding), resizable(resizes)
    {
    }

    [[nodiscard]] ColorManager::Type getBackground()        const { return background; }
    [[nodiscard]] ColorManager::Type getBackgroundHover()   const { return backgroundHover; }
    [[nodiscard]] ColorManager::Type getBackgroundClicked() const { return backgroundClicked; }
    [[nodiscard]] ColorManager::Type getOutline()           const { return outline; }
    [[nodiscard]] ColorManager::Type getOutlineHover()      const { return outlineHover; }
    [[nodiscard]] ColorManager::Type getOutlineClicked()    const { return outlineClicked; }
    [[nodiscard]] ColorManager::Type getText()              const { return text; }
    [[nodiscard]] ColorManager::Type getTextHover()         const { return textHover; }
    [[nodiscard]] ColorManager::Type getTextClicked()       const { return textClicked; }
    [[nodiscard]] FontManager::Type  getFont()              const { return font; }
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
    ColorManager::Type textHover;
    ColorManager::Type textClicked;
    FontManager::Type  font;
    float outlineWidth;
    float outlineRounding;
    bool  resizable;
};
