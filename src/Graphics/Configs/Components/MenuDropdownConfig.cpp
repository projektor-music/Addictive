/*
  ==============================================================================

    MenuDropdownConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MenuDropdownConfig.h"

//==============================================================================

const FieldTable<MenuDropdownConfig>& MenuDropdownConfig::describeFields()
{
    static const FieldTable<MenuDropdownConfig> table {
        Fields::member("itemKey", &MenuDropdownConfig::itemKey),
        Fields::member("backgroundKey", &MenuDropdownConfig::backgroundKey),
        Fields::member("outlineKey", &MenuDropdownConfig::outlineKey),
        Fields::member("textKey", &MenuDropdownConfig::textKey),
        Fields::member("font", &MenuDropdownConfig::font),
        Fields::member("textHeight", &MenuDropdownConfig::textHeight, FieldBounds::nonNegative()),
        Fields::member("outlineWidth", &MenuDropdownConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("outlineRounding", &MenuDropdownConfig::outlineRounding),
        Fields::member("listBackgroundKey", &MenuDropdownConfig::listBackgroundKey),
        Fields::member("listOutlineKey", &MenuDropdownConfig::listOutlineKey),
        Fields::member("maxColumns", &MenuDropdownConfig::maxColumns),
        Fields::member("minColumnWidth", &MenuDropdownConfig::minColumnWidth, FieldBounds::nonNegative()),
        Fields::member("maxColumnWidth", &MenuDropdownConfig::maxColumnWidth, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &MenuDropdownConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &MenuDropdownConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &MenuDropdownConfig::marginKey),
        Fields::member("paddingKey", &MenuDropdownConfig::paddingKey),
        Fields::member("justification", &MenuDropdownConfig::justification),
        Fields::member("opensUpward", &MenuDropdownConfig::opensUpward),
    };

    return table;
}
