/*
  ==============================================================================

    ButtonTextConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ButtonTextConfig.h"

//==============================================================================

const FieldTable<ButtonTextConfig>& ButtonTextConfig::describeFields()
{
    static const FieldTable<ButtonTextConfig> table {
        Fields::member("backgroundKey", &ButtonTextConfig::backgroundKey),
        Fields::member("outlineKey", &ButtonTextConfig::outlineKey),
        Fields::member("textKey", &ButtonTextConfig::textKey),
        Fields::member("font", &ButtonTextConfig::font),
        Fields::member("textHeight", &ButtonTextConfig::textHeight, FieldBounds::nonNegative()),
        Fields::member("outlineWidth", &ButtonTextConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("outlineRounding", &ButtonTextConfig::outlineRounding),
        Fields::member("latching", &ButtonTextConfig::latching),
        Fields::member("fixedWidth", &ButtonTextConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &ButtonTextConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &ButtonTextConfig::marginKey),
    };

    return table;
}
