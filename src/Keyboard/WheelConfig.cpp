/*
  ==============================================================================

    WheelConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "WheelConfig.h"

//==============================================================================

const FieldTable<WheelConfig>& WheelConfig::describeFields()
{
    static const FieldTable<WheelConfig> table {
        Fields::member("trackKey", &WheelConfig::trackKey),
        Fields::member("thumbKey", &WheelConfig::thumbKey),
        Fields::member("outlineKey", &WheelConfig::outlineKey),
        Fields::member("thumbHeight", &WheelConfig::thumbHeight, FieldBounds::nonNegative()),
        Fields::member("outlineWidth", &WheelConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("cornerRadius", &WheelConfig::cornerRadius, FieldBounds::nonNegative()),
    };

    return table;
}
