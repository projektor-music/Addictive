/*
  ==============================================================================

    MenuDropdownConfig.h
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
        @param textHeight        MAXIMUM font height in pixels for the trigger's own text, not a fixed
                                 size -- capped to the trigger's content box height when that is
                                 shorter. Separate from the rows' MenuItemConfig::textHeight, so the
                                 two can disagree.
        @param outlineWidth      Trigger/list border stroke width in pixels.
        @param outlineRounding   Corner radius of the trigger's rounded outline in pixels (the list panel is square).
        @param listBackgroundKey Key for the fill colour behind the opened row list panel.
        @param listOutlineKey    Key for the border colour around the opened row list panel.
        @param minColumnWidth    Pixel floor for one column of the opened list, whatever its labels
                                 measure. Keeps a menu of very short labels from rendering as a sliver.
        @param maxColumnWidth    Pixel ceiling for the same. A label longer than this still ellipsizes
                                 -- the ceiling is what stops one long entry dragging the whole list
                                 across the window. Required rather than defaulted, so adding a menu
                                 forces a decision about its width instead of inheriting one silently.
        @param fixedWidth        Pixel width the trigger keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight       Pixel height, same rule as fixedWidth.
        @param marginKey         Key for the trigger's margin -- the band outside its border, which its
                                 parent's layout leaves empty around it -- or std::nullopt for none.
        @param paddingKey        Key for the trigger's padding -- the band inside its border that its
                                 selected text is drawn within -- or std::nullopt for none. Only the left
                                 edge is non-zero today; it replaced a textOffset int carrying the same
                                 number.
        @param justification     How the selected item's text is aligned inside the dropdown's content
                                 box, which a dropdown in a row of centred controls sets rather than
                                 inherits.
        @param opensUpward       Whether the list opens above the trigger instead of below it, for a
                                 trigger near the window's bottom edge.
    */
    MenuDropdownConfig(ConfigKeys::MenuItemType itemKey,
                       ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                       ConfigKeys::StateColorType textKey, FontManager::Type font, int textHeight,
                       float outlineWidth, float outlineRounding,
                       ConfigKeys::StateColorType listBackgroundKey, ConfigKeys::StateColorType listOutlineKey,
                       int maxColumns, int minColumnWidth, int maxColumnWidth,
                       std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                       std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                       std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt,
                       juce::Justification justification = juce::Justification::centredLeft,
                       bool opensUpward = false)
        : itemKey(itemKey),
          backgroundKey(backgroundKey), outlineKey(outlineKey), textKey(textKey), font(font), textHeight(textHeight),
          outlineWidth(outlineWidth), outlineRounding(outlineRounding),
          listBackgroundKey(listBackgroundKey), listOutlineKey(listOutlineKey), maxColumns(maxColumns),
          minColumnWidth(minColumnWidth), maxColumnWidth(maxColumnWidth),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), marginKey(marginKey), paddingKey(paddingKey),
          justification(justification), opensUpward(opensUpward)
    {
    }

    [[nodiscard]] ConfigKeys::MenuItemType   getItemKey()           const { return itemKey; }
    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()     const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()        const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTextKey()           const { return textKey; }
    [[nodiscard]] FontManager::Type  getFont()                  const { return font; }
    [[nodiscard]] int   getTextHeight()                         const { return textHeight; }
    [[nodiscard]] float getOutlineWidth()                       const { return outlineWidth; }
    [[nodiscard]] float getOutlineRounding()                    const { return outlineRounding; }
    [[nodiscard]] ConfigKeys::StateColorType getListBackgroundKey() const { return listBackgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getListOutlineKey()    const { return listOutlineKey; }
    [[nodiscard]] juce::Justification        getJustification()     const { return justification; }
    [[nodiscard]] bool                       isOpeningUpward()      const { return opensUpward; }

    /**
        How many columns an open list may grow to before it starts scrolling instead.

        A list that outgrows its height wraps into another column rather than scrolling, because the
        window has horizontal room the vertical axis does not -- more options stay visible at once.
        Scrolling is what happens after this many columns are full, not before.
    */
    [[nodiscard]] int getMaxColumns()                           const { return maxColumns; }

    /**
        The pixel range one column of the opened list may size itself to.

        The list measures its own widest label and clamps into this range; it never takes its width
        from the anchor it opens against, which is what made a menu hung off an 18px icon button
        render every row as an ellipsis. The anchor's width still acts as a floor underneath both, so
        a dropdown's list keeps lining up with its trigger.
    */
    [[nodiscard]] int getMinColumnWidth()                       const { return minColumnWidth; }
    [[nodiscard]] int getMaxColumnWidth()                       const { return maxColumnWidth; }
    [[nodiscard]] std::optional<int> getFixedWidth()            const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()           const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const MenuDropdownConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<MenuDropdownConfig>& describeFields()
    {
        static const FieldTable<MenuDropdownConfig> table {
            Fields::member("itemKey", &MenuDropdownConfig::itemKey),
            Fields::member("backgroundKey", &MenuDropdownConfig::backgroundKey),
            Fields::member("outlineKey", &MenuDropdownConfig::outlineKey),
            Fields::member("textKey", &MenuDropdownConfig::textKey),
            Fields::member("font", &MenuDropdownConfig::font),
            Fields::member("textHeight", &MenuDropdownConfig::textHeight, FieldBounds::nonNegative()),
            Fields::member("outlineWidth", &MenuDropdownConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("outlineRounding", &MenuDropdownConfig::outlineRounding),
            Fields::member("listBackgroundKey", &MenuDropdownConfig::listBackgroundKey),
            Fields::member("listOutlineKey", &MenuDropdownConfig::listOutlineKey),
            Fields::member("maxColumns", &MenuDropdownConfig::maxColumns),
            Fields::member("minColumnWidth", &MenuDropdownConfig::minColumnWidth, FieldBounds::nonNegative()),
            Fields::member("maxColumnWidth", &MenuDropdownConfig::maxColumnWidth, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &MenuDropdownConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &MenuDropdownConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &MenuDropdownConfig::marginKey),
            Fields::member("paddingKey", &MenuDropdownConfig::paddingKey),
            Fields::member("justification", &MenuDropdownConfig::justification),
            Fields::member("opensUpward", &MenuDropdownConfig::opensUpward),
        };

        return table;
    }

private:
    ConfigKeys::MenuItemType itemKey;
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType textKey;
    FontManager::Type  font;
    int   textHeight;
    float outlineWidth;
    float outlineRounding;
    ConfigKeys::StateColorType listBackgroundKey;
    ConfigKeys::StateColorType listOutlineKey;
    int maxColumns;
    int minColumnWidth;
    int maxColumnWidth;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
    juce::Justification justification;
    bool opensUpward;
};
