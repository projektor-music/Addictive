/*
  ==============================================================================

    TuningConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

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

    @param wholeFieldKey       Key for the integer-valued tuning fields.
    @param wholeFieldOctaveKey Key for the octave field (a finer sensitivity).
    @param decimalFieldKey     Key for the fractional (coarse pitch) field.
    @param descriptorKey       Key for the static descriptor labels naming each field.
    @param outlineKey          Key for the colour of the box the TuningComponent draws around itself.
    @param fixedWidth          Pixel width the unit keeps while non-resizable — an absolute constant
                               authored against the 1300x700 default (100%) reference, never derived
                               from the window's actual size at runtime.
    @param fixedHeight         Pixel height, same rule as fixedWidth.
    @param resizes             Whether the unit rescales with its parent (true) or keeps a fixed shape (false).
*/
class TuningConfig
{
public:
    /**
        @param wholeFieldKey       Key for the integer-valued tuning fields.
        @param wholeFieldOctaveKey Key for the octave field (a finer sensitivity).
        @param decimalFieldKey     Key for the fractional (coarse pitch) field.
        @param descriptorKey       Key for the static descriptor labels naming each field.
        @param outlineKey          Key for the colour of the box the TuningComponent draws around itself.
        @param fixedWidth          Pixel width the unit keeps while non-resizable — an absolute constant
                                   authored against the 1300x700 default (100%) reference, never derived
                                   from the window's actual size at runtime.
        @param fixedHeight         Pixel height, same rule as fixedWidth.
        @param resizes             Whether the unit rescales with its parent (true) or keeps a fixed shape (false).
    */
    TuningConfig(ConfigKeys::TextLabelDraggableType wholeFieldKey, ConfigKeys::TextLabelDraggableType wholeFieldOctaveKey,
                 ConfigKeys::TextLabelDraggableType decimalFieldKey, ConfigKeys::TextLabelStaticType descriptorKey,
                 ConfigKeys::StateColorType outlineKey, int fixedWidth, int fixedHeight, bool resizes)
        : wholeFieldKey(wholeFieldKey), wholeFieldOctaveKey(wholeFieldOctaveKey),
          decimalFieldKey(decimalFieldKey), descriptorKey(descriptorKey),
          outlineKey(outlineKey), fixedWidth(fixedWidth), fixedHeight(fixedHeight), resizable(resizes)
    {
    }

    [[nodiscard]] ConfigKeys::TextLabelDraggableType getWholeFieldKey()       const { return wholeFieldKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getWholeFieldOctaveKey() const { return wholeFieldOctaveKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getDecimalFieldKey()     const { return decimalFieldKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getDescriptorKey()       const { return descriptorKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()                  const { return outlineKey; }
    [[nodiscard]] int getFixedWidth()                                         const { return fixedWidth; }
    [[nodiscard]] int getFixedHeight()                                        const { return fixedHeight; }
    [[nodiscard]] bool isResizable()                                          const { return resizable; }

private:
    ConfigKeys::TextLabelDraggableType wholeFieldKey;
    ConfigKeys::TextLabelDraggableType wholeFieldOctaveKey;
    ConfigKeys::TextLabelDraggableType decimalFieldKey;
    ConfigKeys::TextLabelStaticType    descriptorKey;
    ConfigKeys::StateColorType outlineKey;
    int fixedWidth;
    int fixedHeight;
    bool resizable;
};
