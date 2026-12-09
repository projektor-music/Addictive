/*
  ==============================================================================

    BoxSliderHorizontalConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "BoxSliderHorizontalConfig.h"

//==============================================================================

const FieldTable<BoxSliderHorizontalConfig>& BoxSliderHorizontalConfig::describeFields()
{
    static const FieldTable<BoxSliderHorizontalConfig> table {
        Fields::member("backgroundKey", &BoxSliderHorizontalConfig::backgroundKey),
        Fields::member("outlineKey", &BoxSliderHorizontalConfig::outlineKey),
        Fields::member("valueDisplayKey", &BoxSliderHorizontalConfig::valueDisplayKey),
        Fields::member("outlineWidth", &BoxSliderHorizontalConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("modulatable", &BoxSliderHorizontalConfig::modulatable),
        Fields::member("reverseValue", &BoxSliderHorizontalConfig::reverseValue),
        Fields::member("dragSensitivity", &BoxSliderHorizontalConfig::dragSensitivity),
        Fields::member("fixedWidth", &BoxSliderHorizontalConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &BoxSliderHorizontalConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &BoxSliderHorizontalConfig::marginKey),
        Fields::member("paddingKey", &BoxSliderHorizontalConfig::paddingKey),
    };

    return table;
}
