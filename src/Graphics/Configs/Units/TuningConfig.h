/*
  ==============================================================================

    TuningConfig.h
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Visual style data for a TuningComponent.

    Holds the keys for its children: a general TextLabelDraggable key for four of the five
    fields, a dedicated one for octave (whose sensitivity differs), and one TextLabelStatic key
    shared by the descriptor labels naming each field. Coarse pitch used to need a third key of
    its own, to print two decimals where the others printed none; the parameter carries that
    now, which left the two keys identical. Each field's bound parameter and each
    descriptor's text are supplied at construction. outlineKey is a StateColorType key rather
    than a raw ColorManager::Type value — it resolves (via ConfigFactory::getStateColorConfig)
    to a StateColorConfig carrying this role's base colour. This is a single-state role
    (TuningComponent only ever reads .getBase()); hover/select on its StateColorConfig entry
    stay std::nullopt.
*/
class TuningConfig
{
public:
    /**
        @param fieldKey            Key for every tuning field but octave.
        @param octaveFieldKey      Key for the octave field, whose drag sensitivity differs.
        @param descriptorKey       Key for the static descriptor labels naming each field.
        @param backgroundKey       Key for the fill behind the unit, drawn inside the same box as the outline.

        @param outlineKey          Key for the colour of the box the TuningComponent draws around itself.
        @param fixedWidth          Pixel width the unit keeps on that axis — an absolute constant authored
                                   against the 1300x746 default (100%) reference, never derived from the
                                   window's actual size at runtime. std::nullopt means that axis flexes.
        @param fixedHeight         Pixel height, same rule as fixedWidth.
        @param paddingKey          Key for the unit's padding -- the band inside its own border, which its
                                   two columns of children are laid out within -- or std::nullopt for none.
    */
    TuningConfig(ConfigKeys::TextLabelDraggableType fieldKey, ConfigKeys::TextLabelDraggableType octaveFieldKey,
                 ConfigKeys::TextLabelStaticType descriptorKey,
                 ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,

                 std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                 std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : fieldKey(fieldKey), octaveFieldKey(octaveFieldKey), descriptorKey(descriptorKey),
          backgroundKey(backgroundKey), outlineKey(outlineKey),

          fixedWidth(fixedWidth), fixedHeight(fixedHeight), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::TextLabelDraggableType getFieldKey()           const { return fieldKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getOctaveFieldKey()     const { return octaveFieldKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getDescriptorKey()       const { return descriptorKey; }
    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()               const { return backgroundKey; }

    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()                  const { return outlineKey; }
    [[nodiscard]] std::optional<int> getFixedWidth()                         const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()                        const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey()        const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const TuningConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<TuningConfig>& describeFields()
    {
        static const FieldTable<TuningConfig> table {
            Fields::member("fieldKey", &TuningConfig::fieldKey),
            Fields::member("octaveFieldKey", &TuningConfig::octaveFieldKey),
            Fields::member("descriptorKey", &TuningConfig::descriptorKey),
            Fields::member("backgroundKey", &TuningConfig::backgroundKey),
            Fields::member("outlineKey", &TuningConfig::outlineKey),
            Fields::member("fixedWidth", &TuningConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &TuningConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &TuningConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::TextLabelDraggableType fieldKey;
    ConfigKeys::TextLabelDraggableType octaveFieldKey;
    ConfigKeys::TextLabelStaticType    descriptorKey;
    ConfigKeys::StateColorType backgroundKey;

    ConfigKeys::StateColorType outlineKey;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
