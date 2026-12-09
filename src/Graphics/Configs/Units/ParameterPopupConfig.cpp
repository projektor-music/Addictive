/*
  ==============================================================================

    ParameterPopupConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ParameterPopupConfig.h"

//==============================================================================

const FieldTable<ParameterPopupConfig>& ParameterPopupConfig::describeFields()
{
    static const FieldTable<ParameterPopupConfig> table {
        Fields::member("backgroundKey", &ParameterPopupConfig::backgroundKey),
        Fields::member("outlineKey", &ParameterPopupConfig::outlineKey),
        Fields::member("nameKey", &ParameterPopupConfig::nameKey),
        Fields::member("rangeKey", &ParameterPopupConfig::rangeKey),
        Fields::member("valueKey", &ParameterPopupConfig::valueKey),
        Fields::member("outlineWidth", &ParameterPopupConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &ParameterPopupConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &ParameterPopupConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &ParameterPopupConfig::paddingKey),
        Fields::member("marginKey", &ParameterPopupConfig::marginKey),
    };

    return table;
}
