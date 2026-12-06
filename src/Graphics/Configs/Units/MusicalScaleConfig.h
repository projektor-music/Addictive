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
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Layout and style data for a MusicalScaleComponent: the keys of the four widgets it builds, the
    colours of the box it draws around itself, and its fixed size.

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

    **It authors no descriptor width either, for the same reason, as of 2026-09-11.** The column is
    TuningComponent::labelBandWidth(), because the two units are drawn as one stack and a band each
    unit authored for itself could only ever agree by coincidence -- these two were 8px apart at
    every width but the one they were measured at.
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
        @param fixedWidth      Pixel width the unit keeps on that axis -- an absolute constant
                               authored against the 1300x746 reference, never derived from the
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
                       std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                       std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : menuKey(menuKey), descriptorKey(descriptorKey), toggleKey(toggleKey),
          backgroundKey(backgroundKey), outlineKey(outlineKey),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::MenuDropdownType    getMenuKey()       const { return menuKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getDescriptorKey() const { return descriptorKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType      getToggleKey()     const { return toggleKey; }
    [[nodiscard]] ConfigKeys::StateColorType      getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType      getOutlineKey()    const { return outlineKey; }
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

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<MusicalScaleConfig>& describeFields()
    {
        static const FieldTable<MusicalScaleConfig> table {
            Fields::member("menuKey", &MusicalScaleConfig::menuKey),
            Fields::member("descriptorKey", &MusicalScaleConfig::descriptorKey),
            Fields::member("toggleKey", &MusicalScaleConfig::toggleKey),
            Fields::member("backgroundKey", &MusicalScaleConfig::backgroundKey),
            Fields::member("outlineKey", &MusicalScaleConfig::outlineKey),
            Fields::member("fixedWidth", &MusicalScaleConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &MusicalScaleConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &MusicalScaleConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::MenuDropdownType    menuKey;
    ConfigKeys::TextLabelStaticType descriptorKey;
    ConfigKeys::ButtonTextType      toggleKey;
    ConfigKeys::StateColorType      backgroundKey;
    ConfigKeys::StateColorType      outlineKey;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
