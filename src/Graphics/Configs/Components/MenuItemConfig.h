/*
  ==============================================================================

    MenuItemConfig.h
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a MenuItemComponent — one row inside an opened MenuDropdownComponent.

    Mirrors ButtonTextConfig's 3-state colour model (base/hover/clicked) but drops corner
    rounding: rows tile edge-to-edge in a list, so outlineWidth is reused as a bottom divider
    line's thickness instead of a rounded-rect stroke. Colour fields are StateColorType keys
    rather than raw ColorManager::Type values, shared with MenuDropdownConfig's trigger box via
    the PresetBrowserMenu_* keys (see ConfigKeys.h) — the dropdown and its rows are permanently
    co-located, so one edit restyles both. Holds only shared style; the row's label text and its
    index are per-instance and stay constructor arguments, so one MenuItemConfig can style every
    row of every dropdown built from the same key.

    @param backgroundKey Key for the fill colour's base/hover/select states.
    @param outlineKey    Key for the bottom divider line colour's base/hover/select states.
    @param textKey       Key for the label text colour's base/hover/select states.
    @param font          Font used for the label text.
    @param textHeight    Font height in pixels.
    @param textOffset    Left x-offset of the label text in pixels.
    @param outlineWidth  Bottom divider line thickness in pixels.
    @param rowHeight     Fixed pixel height of one row; drives the list container's total height.
    @param resizes       Whether the row rescales with its parent (true) or keeps a fixed shape (false).
*/
class MenuItemConfig
{
public:
    /**
        @param backgroundKey Key for the fill colour's base/hover/select states.
        @param outlineKey    Key for the bottom divider line colour's base/hover/select states.
        @param textKey       Key for the label text colour's base/hover/select states.
        @param font          Font used for the label text.
        @param textHeight    Font height in pixels.
        @param textOffset    Left x-offset of the label text in pixels.
        @param outlineWidth  Bottom divider line thickness in pixels.
        @param rowHeight     Fixed pixel height of one row; drives the list container's total height.
        @param resizes       Whether the row rescales with its parent (true) or keeps a fixed shape (false).
    */
    MenuItemConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                   ConfigKeys::StateColorType textKey, FontManager::Type font,
                   int textHeight, int textOffset, float outlineWidth, int rowHeight, bool resizes)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), textKey(textKey), font(font),
          textHeight(textHeight), textOffset(textOffset), outlineWidth(outlineWidth),
          rowHeight(rowHeight), resizable(resizes)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTextKey()       const { return textKey; }
    [[nodiscard]] FontManager::Type  getFont()              const { return font; }
    [[nodiscard]] int   getTextHeight()                     const { return textHeight; }
    [[nodiscard]] int   getTextOffset()                     const { return textOffset; }
    [[nodiscard]] float getOutlineWidth()                   const { return outlineWidth; }
    [[nodiscard]] int   getRowHeight()                      const { return rowHeight; }
    [[nodiscard]] bool  isResizable()                       const { return resizable; }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType textKey;
    FontManager::Type  font;
    int   textHeight;
    int   textOffset;
    float outlineWidth;
    int   rowHeight;
    bool  resizable;
};
