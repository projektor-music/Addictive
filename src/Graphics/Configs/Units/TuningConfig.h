/*
  ==============================================================================

    TuningConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a TuningComponent.

    Holds the keys for its children: a general TextLabelDraggable key for the whole-number
    fields (semitone, cent, frequency offset), a dedicated one for the octave field (finer
    sensitivity), one for the 2-decimal coarse-pitch field, and one TextLabelStatic key shared
    by the descriptor labels naming each field. Each field's bound parameter and each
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
        @param wholeFieldKey       Key for the integer-valued tuning fields.
        @param wholeFieldOctaveKey Key for the octave field (a finer sensitivity).
        @param decimalFieldKey     Key for the fractional (coarse pitch) field.
        @param descriptorKey       Key for the static descriptor labels naming each field.
        @param backgroundKey       Key for the fill behind the unit, drawn inside the same box as the outline.

        @param outlineKey          Key for the colour of the box the TuningComponent draws around itself.
        @param fixedWidth          Pixel width the unit keeps on that axis — an absolute constant authored
                                   against the 1300x700 default (100%) reference, never derived from the
                                   window's actual size at runtime. std::nullopt means that axis flexes.
        @param fixedHeight         Pixel height, same rule as fixedWidth.
        @param paddingKey          Key for the unit's padding -- the band inside its own border, which its
                                   two columns of children are laid out within -- or std::nullopt for none.
    */
    TuningConfig(ConfigKeys::TextLabelDraggableType wholeFieldKey, ConfigKeys::TextLabelDraggableType wholeFieldOctaveKey,
                 ConfigKeys::TextLabelDraggableType decimalFieldKey, ConfigKeys::TextLabelStaticType descriptorKey,
                 ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,

                 std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                 std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : wholeFieldKey(wholeFieldKey), wholeFieldOctaveKey(wholeFieldOctaveKey),
          decimalFieldKey(decimalFieldKey), descriptorKey(descriptorKey),
          backgroundKey(backgroundKey), outlineKey(outlineKey),

          fixedWidth(fixedWidth), fixedHeight(fixedHeight), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::TextLabelDraggableType getWholeFieldKey()       const { return wholeFieldKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getWholeFieldOctaveKey() const { return wholeFieldOctaveKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getDecimalFieldKey()     const { return decimalFieldKey; }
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

private:
    ConfigKeys::TextLabelDraggableType wholeFieldKey;
    ConfigKeys::TextLabelDraggableType wholeFieldOctaveKey;
    ConfigKeys::TextLabelDraggableType decimalFieldKey;
    ConfigKeys::TextLabelStaticType    descriptorKey;
    ConfigKeys::StateColorType backgroundKey;

    ConfigKeys::StateColorType outlineKey;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
