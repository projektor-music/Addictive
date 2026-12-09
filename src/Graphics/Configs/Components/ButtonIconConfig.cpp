/*
  ==============================================================================

    ButtonIconConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ButtonIconConfig.h"

//==============================================================================

const FieldTable<ButtonIconConfig>& ButtonIconConfig::describeFields()
{
    static const FieldTable<ButtonIconConfig> table {
        Fields::member("backgroundKey", &ButtonIconConfig::backgroundKey),
        Fields::member("outlineKey", &ButtonIconConfig::outlineKey),
        Fields::member("iconKey", &ButtonIconConfig::iconKey),
        Fields::member("font", &ButtonIconConfig::font),
        Fields::member("textHeight", &ButtonIconConfig::textHeight, FieldBounds::nonNegative()),
        Fields::member("outlineWidth", &ButtonIconConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("outlineRounding", &ButtonIconConfig::outlineRounding),
        Fields::member("fixedWidth", &ButtonIconConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &ButtonIconConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &ButtonIconConfig::marginKey),
        Fields::member("latching", &ButtonIconConfig::latching),
    };

    return table;
}
