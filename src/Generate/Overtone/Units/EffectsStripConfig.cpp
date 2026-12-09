/*
  ==============================================================================

    EffectsStripConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "EffectsStripConfig.h"

//==============================================================================

const FieldTable<EffectsStripConfig>& EffectsStripConfig::describeFields()
{
    static const FieldTable<EffectsStripConfig> table {
        Fields::member("lockedSlotKey", &EffectsStripConfig::lockedSlotKey),
        Fields::member("insertSlotKey", &EffectsStripConfig::insertSlotKey),
        Fields::member("gutterWidth", &EffectsStripConfig::gutterWidth, FieldBounds::nonNegative()),
        Fields::member("pathThickness", &EffectsStripConfig::pathThickness, FieldBounds::nonNegative()),
        Fields::member("pathCornerRadius", &EffectsStripConfig::pathCornerRadius, FieldBounds::nonNegative()),
        Fields::member("arrowLength", &EffectsStripConfig::arrowLength),
        Fields::member("arrowWidth", &EffectsStripConfig::arrowWidth, FieldBounds::nonNegative()),
        Fields::member("pathKey", &EffectsStripConfig::pathKey),
        Fields::member("pathInactiveKey", &EffectsStripConfig::pathInactiveKey),
        Fields::member("paddingKey", &EffectsStripConfig::paddingKey),
    };

    return table;
}
