/*
  ==============================================================================

    BoxSliderVerticalConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "BoxSliderVerticalConfig.h"

//==============================================================================

const FieldTable<BoxSliderVerticalConfig>& BoxSliderVerticalConfig::describeFields()
{
    static const FieldTable<BoxSliderVerticalConfig> table {
        Fields::member("backgroundKey", &BoxSliderVerticalConfig::backgroundKey),
        Fields::member("outlineKey", &BoxSliderVerticalConfig::outlineKey),
        Fields::member("valueDisplayKey", &BoxSliderVerticalConfig::valueDisplayKey),
        Fields::member("outlineWidth", &BoxSliderVerticalConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("modulatable", &BoxSliderVerticalConfig::modulatable),
        Fields::member("reverseValue", &BoxSliderVerticalConfig::reverseValue),
        Fields::member("dragSensitivity", &BoxSliderVerticalConfig::dragSensitivity),
        Fields::member("fixedWidth", &BoxSliderVerticalConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &BoxSliderVerticalConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &BoxSliderVerticalConfig::marginKey),
        Fields::member("paddingKey", &BoxSliderVerticalConfig::paddingKey),
    };

    return table;
}
