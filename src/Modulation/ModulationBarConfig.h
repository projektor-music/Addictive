/*
  ==============================================================================

    ModulationBarConfig.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================
/**
    Layout data for a ModulationBarComponent, the strip of chips across the top of the dock.

    It holds its chip's KEY rather than a chip config, which is what keeps this file free of any
    ConfigFactory include and so free of the circular dependency that would follow -- the same rule
    every composite's config in the project follows.

    The chip WIDTH lives here rather than on the chip's own config, and that is deliberate: a chip's
    width is a property of the row it tiles, not of the chip, and putting it on the chip would give
    the bar a geometry it could not change without restyling the chip itself. The chip's HEIGHT is
    the bar's own, so there is no third number.
*/
class ModulationBarConfig
{
public:
    /**
        @param chipKey   Key shared by every chip the bar builds.
        @param chipWidth Pixel width of one chip.
        @param chipGap   Pixels between two chips.
        @param paddingKey Key for the inset between the bar's bounds and the row of chips, or
                          std::nullopt for none.
    */
    ModulationBarConfig(ConfigKeys::ModulationChipType chipKey, int chipWidth, int chipGap,
                        std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : chipKey(chipKey), chipWidth(chipWidth), chipGap(chipGap), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::ModulationChipType getChipKey() const { return chipKey; }
    [[nodiscard]] int getChipWidth() const { return chipWidth; }
    [[nodiscard]] int getChipGap()   const { return chipGap; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked. Compares stored data, not
        rendered outcome -- two configs whose fields differ are unequal even where both resolve to
        the same appearance.
    */
    bool operator==(const ModulationBarConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ModulationBarConfig>& describeFields()
    {
        static const FieldTable<ModulationBarConfig> table {
            Fields::member("chipKey", &ModulationBarConfig::chipKey),
            Fields::member("chipWidth", &ModulationBarConfig::chipWidth, FieldBounds::nonNegative()),
            Fields::member("chipGap", &ModulationBarConfig::chipGap, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &ModulationBarConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::ModulationChipType chipKey;
    int chipWidth;
    int chipGap;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
