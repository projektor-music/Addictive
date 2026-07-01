/*
  ==============================================================================

    TuningConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a TuningComponent.

    Holds the keys for its children: a general TextLabelDraggable key for the whole-number
    fields (semitone, cent, frequency offset), a dedicated one for the octave field (finer
    sensitivity), one for the 2-decimal coarse-pitch field, and one TextLabelStatic key shared
    by the descriptor labels naming each field. Each field's bound parameter and each
    descriptor's text are supplied at construction.

    @param wholeFieldKey       Key for the integer-valued tuning fields.
    @param wholeFieldOctaveKey Key for the octave field (a finer sensitivity).
    @param decimalFieldKey     Key for the fractional (coarse pitch) field.
    @param descriptorKey       Key for the static descriptor labels naming each field.
    @param outline             Colour of the box the TuningComponent draws around itself.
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
        @param outline             Colour of the box the TuningComponent draws around itself.
        @param resizes             Whether the unit rescales with its parent (true) or keeps a fixed shape (false).
    */
    TuningConfig(ConfigKeys::TextLabelDraggableType wholeFieldKey, ConfigKeys::TextLabelDraggableType wholeFieldOctaveKey,
                 ConfigKeys::TextLabelDraggableType decimalFieldKey, ConfigKeys::TextLabelStaticType descriptorKey,
                 ColorManager::Type outline, bool resizes)
        : wholeFieldKey(wholeFieldKey), wholeFieldOctaveKey(wholeFieldOctaveKey),
          decimalFieldKey(decimalFieldKey), descriptorKey(descriptorKey),
          outline(outline), resizable(resizes)
    {
    }

    [[nodiscard]] ConfigKeys::TextLabelDraggableType getWholeFieldKey()       const { return wholeFieldKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getWholeFieldOctaveKey() const { return wholeFieldOctaveKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getDecimalFieldKey()     const { return decimalFieldKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getDescriptorKey()       const { return descriptorKey; }
    [[nodiscard]] ColorManager::Type getOutline()                             const { return outline; }
    [[nodiscard]] bool isResizable()                                          const { return resizable; }

private:
    ConfigKeys::TextLabelDraggableType wholeFieldKey;
    ConfigKeys::TextLabelDraggableType wholeFieldOctaveKey;
    ConfigKeys::TextLabelDraggableType decimalFieldKey;
    ConfigKeys::TextLabelStaticType    descriptorKey;
    ColorManager::Type outline;
    bool resizable;
};
