/*
  ==============================================================================

    MusicalScaleConfig.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Layout and style data for a MusicalScaleComponent: the keys of the four widgets it builds, the
    colours of the box it draws around itself, its fixed size, and the width of its descriptor
    column.

    Lives in Graphics/Configs/Units/ because its component lives in Graphics/Units/: the unit is
    shared by every oscillator type rather than owned by one, so it is part of the reusable library
    and its config follows the library's own rule -- the split OutputSectionConfig established.

    **It deliberately authors no row height, and that is the one number missing on purpose.** The
    unit's three rows are equal thirds of its own padded content, which is exactly how the tuning
    unit directly below it divides its left column. Authoring a row height here would create a second
    source of truth for a relationship whose whole point is that the two stacked units line up: the
    rows would match today and drift the first time either number was retuned alone. Sizing by
    division means they match by construction.

    One menu key serves both dropdowns. Key and Scale differ only in the tree they are given, which
    is per-instance content rather than style -- the same rule that gives the output module's two
    toggles one key.

    labelWidth is the horizontal counterpart of that division: the rows decide how much height a
    control gets, this decides how much of the row goes to its descriptor. It is a pixel width rather
    than a ratio because the descriptors are words -- "KEY" and "SCALE" need the width their font
    needs, and a ratio would resize the text's box without resizing the text.
*/
class MusicalScaleConfig
{
public:
    /**
        @param menuKey         Key SHARED by the key dropdown and the scale dropdown. One key,
                               because the two differ only in the tree they are handed, which is
                               per-instance content.
        @param descriptorKey   Key for the static labels naming the two menus.
        @param toggleKey       Key for the full-width coarse-pitch toggle.
        @param backgroundKey   Key for the fill behind the unit, drawn inside the same box as the
                               outline.
        @param outlineKey      Key for the colour of the box the unit draws around itself.
        @param labelWidth      Pixel width of the descriptor column, taken off the left of the two
                               menu rows. The menu gets whatever is left, so a wider label is a
                               narrower menu trigger -- and the open list sizes itself from its own
                               labels rather than from the trigger, so narrowing this cannot
                               ellipsize a scale name.
        @param fixedWidth      Pixel width the unit keeps on that axis -- an absolute constant
                               authored against the 1300x700 reference, never derived from the
                               window's actual size at runtime. std::nullopt means that axis flexes.
        @param fixedHeight     Pixel height, same rule as fixedWidth.
        @param paddingKey      Key for the unit's padding -- the band inside its own border that its
                               three rows are laid out within -- or std::nullopt for none. Its
                               vertical edges must match the tuning unit's, or the two stacked units
                               stop sharing a row pitch.
    */
    MusicalScaleConfig(ConfigKeys::MenuDropdownType menuKey,
                       ConfigKeys::TextLabelStaticType descriptorKey,
                       ConfigKeys::ButtonTextType toggleKey,
                       ConfigKeys::StateColorType backgroundKey,
                       ConfigKeys::StateColorType outlineKey,
                       int labelWidth,
                       std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                       std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : menuKey(menuKey), descriptorKey(descriptorKey), toggleKey(toggleKey),
          backgroundKey(backgroundKey), outlineKey(outlineKey), labelWidth(labelWidth),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::MenuDropdownType    getMenuKey()       const { return menuKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getDescriptorKey() const { return descriptorKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType      getToggleKey()     const { return toggleKey; }
    [[nodiscard]] ConfigKeys::StateColorType      getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType      getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] int getLabelWidth()  const { return labelWidth; }
    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const MusicalScaleConfig&) const = default;

private:
    ConfigKeys::MenuDropdownType    menuKey;
    ConfigKeys::TextLabelStaticType descriptorKey;
    ConfigKeys::ButtonTextType      toggleKey;
    ConfigKeys::StateColorType      backgroundKey;
    ConfigKeys::StateColorType      outlineKey;
    int labelWidth;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
