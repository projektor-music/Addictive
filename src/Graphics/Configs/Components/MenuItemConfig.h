/*
  ==============================================================================

    MenuItemConfig.h
    Created: 1 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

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
*/
class MenuItemConfig
{
public:
    /**
        @param backgroundKey Key for the fill colour's base/hover/select states.
        @param deepestBackgroundKey Key for the fill used when this row is in the innermost open submenu.
        @param outlineKey    Key for the bottom divider line colour's base/hover/select states.
        @param textKey       Key for the label text colour's base/hover/select states.
        @param font          Font used for the label text.
        @param textHeight    MAXIMUM font height in pixels, not a fixed size -- capped to the row's
                             content box height when that is shorter.
        @param outlineWidth  Bottom divider line thickness in pixels.
        @param rowHeight     Fixed pixel height of one row; drives the list container's total height.
        @param fixedWidth    Pixel width the row keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight   Pixel height, same rule as fixedWidth. Independent of rowHeight above
                              (which drives layout math the list container reads; this is
                              layoutRow()'s own contract).
        @param paddingKey    Key for the row's padding -- the band inside its border that its label is
                              drawn within -- or std::nullopt for none. Only the left edge is non-zero
                              today; it replaced a textOffset int carrying the same number.
    */
    MenuItemConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType deepestBackgroundKey,
                   ConfigKeys::StateColorType outlineKey,
                   ConfigKeys::StateColorType textKey, FontManager::Type font,
                   int textHeight, float outlineWidth, int rowHeight,
                   std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                   std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backgroundKey(backgroundKey), deepestBackgroundKey(deepestBackgroundKey),
          outlineKey(outlineKey), textKey(textKey), font(font),
          textHeight(textHeight), outlineWidth(outlineWidth),
          rowHeight(rowHeight), fixedWidth(fixedWidth), fixedHeight(fixedHeight), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }

    /** Fill for a row in the innermost open submenu -- see MenuListComponent's depth handling. */
    [[nodiscard]] ConfigKeys::StateColorType getDeepestBackgroundKey() const { return deepestBackgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTextKey()       const { return textKey; }
    [[nodiscard]] FontManager::Type  getFont()              const { return font; }
    [[nodiscard]] int   getTextHeight()                     const { return textHeight; }
    [[nodiscard]] float getOutlineWidth()                   const { return outlineWidth; }
    [[nodiscard]] int   getRowHeight()                      const { return rowHeight; }
    [[nodiscard]] std::optional<int> getFixedWidth()        const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()       const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const MenuItemConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<MenuItemConfig>& describeFields()
    {
        static const FieldTable<MenuItemConfig> table {
            Fields::member("backgroundKey", &MenuItemConfig::backgroundKey),
            Fields::member("deepestBackgroundKey", &MenuItemConfig::deepestBackgroundKey),
            Fields::member("outlineKey", &MenuItemConfig::outlineKey),
            Fields::member("textKey", &MenuItemConfig::textKey),
            Fields::member("font", &MenuItemConfig::font),
            Fields::member("textHeight", &MenuItemConfig::textHeight, FieldBounds::nonNegative()),
            Fields::member("outlineWidth", &MenuItemConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("rowHeight", &MenuItemConfig::rowHeight, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &MenuItemConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &MenuItemConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &MenuItemConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType deepestBackgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType textKey;
    FontManager::Type  font;
    int   textHeight;
    float outlineWidth;
    int   rowHeight;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
