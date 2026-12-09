/*
  ==============================================================================

    LfoConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "LfoConfig.h"

//==============================================================================

const FieldTable<LfoConfig>& LfoConfig::describeFields()
{
    static const FieldTable<LfoConfig> table {
        Fields::member("panelKey", &LfoConfig::panelKey),
        Fields::member("editorKey", &LfoConfig::editorKey),
        Fields::member("menuKey", &LfoConfig::menuKey),
        Fields::member("rateFieldKey", &LfoConfig::rateFieldKey),
        Fields::member("controlRowHeight", &LfoConfig::controlRowHeight, FieldBounds::nonNegative()),
        Fields::member("controlRowGap", &LfoConfig::controlRowGap, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &LfoConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &LfoConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &LfoConfig::paddingKey),
        Fields::member("labelKey", &LfoConfig::labelKey),
        Fields::member("labelHeight", &LfoConfig::labelHeight, FieldBounds::nonNegative()),
    };

    return table;
}
