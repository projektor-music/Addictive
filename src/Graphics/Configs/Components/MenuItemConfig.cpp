/*
  ==============================================================================

    MenuItemConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MenuItemConfig.h"

//==============================================================================

const FieldTable<MenuItemConfig>& MenuItemConfig::describeFields()
{
    static const FieldTable<MenuItemConfig> table {
        Fields::member("backgroundKey", &MenuItemConfig::backgroundKey),
        Fields::member("deepestBackgroundKey", &MenuItemConfig::deepestBackgroundKey),
        Fields::member("outlineKey", &MenuItemConfig::outlineKey),
        Fields::member("textKey", &MenuItemConfig::textKey),
        Fields::member("font", &MenuItemConfig::font),
        Fields::member("textHeight", &MenuItemConfig::textHeight, FieldBounds::nonNegative()),
        Fields::member("outlineWidth", &MenuItemConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("rowHeight", &MenuItemConfig::rowHeight, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &MenuItemConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &MenuItemConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &MenuItemConfig::paddingKey),
    };

    return table;
}
