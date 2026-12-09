/*
  ==============================================================================

    KnobConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "KnobConfig.h"

//==============================================================================

const FieldTable<KnobConfig>& KnobConfig::describeFields()
{
    static const FieldTable<KnobConfig> table {
        Fields::member("backgroundKey", &KnobConfig::backgroundKey),
        Fields::member("outlineKey", &KnobConfig::outlineKey),
        Fields::member("valueDisplayKey", &KnobConfig::valueDisplayKey),
        Fields::member("outlineWidth", &KnobConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("arcThickness", &KnobConfig::arcThickness, FieldBounds::nonNegative()),
        Fields::member("startAngleRadians", &KnobConfig::startAngleRadians),
        Fields::member("endAngleRadians", &KnobConfig::endAngleRadians),
        Fields::member("bipolar", &KnobConfig::bipolar),
        Fields::member("modulatable", &KnobConfig::modulatable),
        Fields::member("dragSensitivity", &KnobConfig::dragSensitivity),
        Fields::member("fixedWidth", &KnobConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &KnobConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &KnobConfig::marginKey),
        Fields::member("paddingKey", &KnobConfig::paddingKey),
    };

    return table;
}
