/*
  ==============================================================================

    MenuDropdownConfig.h
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a MenuDropdownComponent — a click-to-open trigger showing the
    current/selected text, styled like ButtonTextConfig (3-state background/outline/text) but
    left-aligned rather than centred, since it displays variable-length selected content.

    A MenuDropdownConfig is referenced (by key) from a parent config the same way HeaderConfig
    holds close/minimize ButtonTextType keys: it holds the ConfigKeys::MenuItemType key its rows
    are built from, so the MenuDropdownComponent resolves and builds MenuItemComponent rows from
    that shared style. outlineWidth/outlineRounding are reused for both the trigger's own
    rounded-rect border and the opened list panel's border (list panel is drawn square, no
    rounding, to keep it visually simple). The trigger's background/outline/text colours are
    StateColorType keys shared with MenuItemConfig via the PresetBrowserMenu_* keys (the
    dropdown and its rows are permanently co-located, so one edit restyles both); listBackground/
    listOutline have no MenuItemConfig equivalent, so they keep their own StateColorType keys.

    @param itemKey           Key for the shared style of every MenuItemComponent row.
    @param backgroundKey     Key for the trigger fill colour's base/hover/select states.
    @param outlineKey        Key for the trigger/list border colour's base/hover/select states.
    @param textKey           Key for the selected-text colour's base/hover/select states.
    @param font              Font used for the selected text.
    @param outlineWidth      Trigger/list border stroke width in pixels.
    @param outlineRounding   Corner radius of the trigger's rounded outline in pixels (the list panel is square).
    @param textOffset        Left x-offset of the selected text in pixels.
    @param listBackgroundKey Key for the fill colour behind the opened row list panel.
    @param listOutlineKey    Key for the border colour around the opened row list panel.
    @param fixedWidth        Pixel width the trigger keeps on that axis, or std::nullopt if that axis flexes.
    @param fixedHeight       Pixel height, same rule as fixedWidth.
*/
class MenuDropdownConfig
{
public:
    /**
        @param itemKey           Key for the shared style of every MenuItemComponent row.
        @param backgroundKey     Key for the trigger fill colour's base/hover/select states.
        @param outlineKey        Key for the trigger/list border colour's base/hover/select states.
        @param textKey           Key for the selected-text colour's base/hover/select states.
        @param font              Font used for the selected text.
        @param outlineWidth      Trigger/list border stroke width in pixels.
        @param outlineRounding   Corner radius of the trigger's rounded outline in pixels (the list panel is square).
        @param textOffset        Left x-offset of the selected text in pixels.
        @param listBackgroundKey Key for the fill colour behind the opened row list panel.
        @param listOutlineKey    Key for the border colour around the opened row list panel.
        @param fixedWidth        Pixel width the trigger keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight       Pixel height, same rule as fixedWidth.
    */
    MenuDropdownConfig(ConfigKeys::MenuItemType itemKey,
                       ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                       ConfigKeys::StateColorType textKey, FontManager::Type font,
                       float outlineWidth, float outlineRounding, int textOffset,
                       ConfigKeys::StateColorType listBackgroundKey, ConfigKeys::StateColorType listOutlineKey,
                       std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt)
        : itemKey(itemKey),
          backgroundKey(backgroundKey), outlineKey(outlineKey), textKey(textKey), font(font),
          outlineWidth(outlineWidth), outlineRounding(outlineRounding), textOffset(textOffset),
          listBackgroundKey(listBackgroundKey), listOutlineKey(listOutlineKey),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight)
    {
    }

    [[nodiscard]] ConfigKeys::MenuItemType   getItemKey()           const { return itemKey; }
    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()     const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()        const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTextKey()           const { return textKey; }
    [[nodiscard]] FontManager::Type  getFont()                  const { return font; }
    [[nodiscard]] float getOutlineWidth()                       const { return outlineWidth; }
    [[nodiscard]] float getOutlineRounding()                    const { return outlineRounding; }
    [[nodiscard]] int   getTextOffset()                         const { return textOffset; }
    [[nodiscard]] ConfigKeys::StateColorType getListBackgroundKey() const { return listBackgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getListOutlineKey()    const { return listOutlineKey; }
    [[nodiscard]] std::optional<int> getFixedWidth()            const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()           const { return fixedHeight; }

private:
    ConfigKeys::MenuItemType itemKey;
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType textKey;
    FontManager::Type  font;
    float outlineWidth;
    float outlineRounding;
    int   textOffset;
    ConfigKeys::StateColorType listBackgroundKey;
    ConfigKeys::StateColorType listOutlineKey;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
};
