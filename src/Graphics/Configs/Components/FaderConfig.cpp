/*
  ==============================================================================

    FaderConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "FaderConfig.h"

//==============================================================================

const FieldTable<FaderConfig>& FaderConfig::describeFields()
{
    static const FieldTable<FaderConfig> table {
        Fields::member("trackKey", &FaderConfig::trackKey),
        Fields::member("fillKey", &FaderConfig::fillKey),
        Fields::member("thumbKey", &FaderConfig::thumbKey),
        Fields::member("outlineKey", &FaderConfig::outlineKey),
        Fields::member("trackWidth", &FaderConfig::trackWidth, FieldBounds::nonNegative()),
        Fields::member("thumbHeight", &FaderConfig::thumbHeight, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &FaderConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("marginKey", &FaderConfig::marginKey),
        Fields::member("paddingKey", &FaderConfig::paddingKey),
    };

    return table;
}
