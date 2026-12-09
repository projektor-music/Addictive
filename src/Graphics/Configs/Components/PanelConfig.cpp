/*
  ==============================================================================

    PanelConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PanelConfig.h"

//==============================================================================

const FieldTable<PanelConfig>& PanelConfig::describeFields()
{
    static const FieldTable<PanelConfig> table {
        Fields::member("headerKey", &PanelConfig::headerKey),
        Fields::member("backgroundKey", &PanelConfig::backgroundKey),
        Fields::member("outlineMainKey", &PanelConfig::outlineMainKey),
        Fields::member("outlineAccentKey", &PanelConfig::outlineAccentKey),
        Fields::member("selectedKey", &PanelConfig::selectedKey),
        Fields::member("backgroundHoverKey", &PanelConfig::backgroundHoverKey),
        Fields::member("outlineWidth", &PanelConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &PanelConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &PanelConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &PanelConfig::paddingKey),
        Fields::member("minimizeToBottom", &PanelConfig::minimizeToBottom),
    };

    return table;
}
