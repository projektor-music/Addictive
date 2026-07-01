/*
  ==============================================================================

    ButtonIconConfig.h
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

//==============================================================================

/**
    Visual style data for a ButtonIconComponent.

    Mirrors ButtonTextConfig field-for-field, swapping the label text color states for icon
    glyph color states. Holds only shared style; the button's icon glyph is a per-instance value
    and stays a constructor argument, so one ButtonIconConfig can serve many buttons with
    different icons (e.g. the preset browser's back/forward/menu buttons).

    @param background        Base fill color.
    @param backgroundHover   Fill color while hovered.
    @param backgroundClicked Fill color while pressed.
    @param outline           Base outline color.
    @param outlineHover      Outline color while hovered.
    @param outlineClicked    Outline color while pressed.
    @param icon              Icon glyph color.
    @param iconHover         Icon glyph color while hovered.
    @param iconClicked       Icon glyph color while pressed.
    @param font              Icon font the glyph is drawn with (FontManager::Icon).
    @param outlineWidth      Outline stroke width in pixels.
    @param outlineRounding   Corner radius of the rounded outline in pixels.
    @param resizes           Whether the button rescales with its parent (true) or keeps a fixed shape (false).
*/
class ButtonIconConfig
{
public:
    /**
        @param background        Base fill color.
        @param backgroundHover   Fill color while hovered.
        @param backgroundClicked Fill color while pressed.
        @param outline           Base outline color.
        @param outlineHover      Outline color while hovered.
        @param outlineClicked    Outline color while pressed.
        @param icon              Icon glyph color.
        @param iconHover         Icon glyph color while hovered.
        @param iconClicked       Icon glyph color while pressed.
        @param font              Icon font the glyph is drawn with (FontManager::Icon).
        @param outlineWidth      Outline stroke width in pixels.
        @param outlineRounding   Corner radius of the rounded outline in pixels.
        @param resizes           Whether the button rescales with its parent (true) or keeps a fixed shape (false).
    */
    ButtonIconConfig(ColorManager::Type background, ColorManager::Type backgroundHover, ColorManager::Type backgroundClicked,
                 ColorManager::Type outline, ColorManager::Type outlineHover, ColorManager::Type outlineClicked,
                 ColorManager::Type icon, ColorManager::Type iconHover, ColorManager::Type iconClicked,
                 FontManager::Type font, float outlineWidth, float outlineRounding, bool resizes)
        : background(background), backgroundHover(backgroundHover), backgroundClicked(backgroundClicked),
          outline(outline), outlineHover(outlineHover), outlineClicked(outlineClicked),
          icon(icon), iconHover(iconHover), iconClicked(iconClicked), font(font),
          outlineWidth(outlineWidth), outlineRounding(outlineRounding), resizable(resizes)
    {
    }

    [[nodiscard]] ColorManager::Type getBackground()        const { return background; }
    [[nodiscard]] ColorManager::Type getBackgroundHover()   const { return backgroundHover; }
    [[nodiscard]] ColorManager::Type getBackgroundClicked() const { return backgroundClicked; }
    [[nodiscard]] ColorManager::Type getOutline()           const { return outline; }
    [[nodiscard]] ColorManager::Type getOutlineHover()      const { return outlineHover; }
    [[nodiscard]] ColorManager::Type getOutlineClicked()    const { return outlineClicked; }
    [[nodiscard]] ColorManager::Type getIcon()              const { return icon; }
    [[nodiscard]] ColorManager::Type getIconHover()         const { return iconHover; }
    [[nodiscard]] ColorManager::Type getIconClicked()       const { return iconClicked; }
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
    ColorManager::Type icon;
    ColorManager::Type iconHover;
    ColorManager::Type iconClicked;
    FontManager::Type  font;
    float outlineWidth;
    float outlineRounding;
    bool  resizable;
};
