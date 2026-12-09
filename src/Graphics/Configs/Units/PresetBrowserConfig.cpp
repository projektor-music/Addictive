/*
  ==============================================================================

    PresetBrowserConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PresetBrowserConfig.h"

//==============================================================================

const FieldTable<PresetBrowserConfig>& PresetBrowserConfig::describeFields()
{
    static const FieldTable<PresetBrowserConfig> table {
        Fields::member("backgroundKey", &PresetBrowserConfig::backgroundKey),
        Fields::member("buttonIconKey", &PresetBrowserConfig::buttonIconKey),
        Fields::member("menuDropdownKey", &PresetBrowserConfig::menuDropdownKey),
        Fields::member("fixedWidth", &PresetBrowserConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &PresetBrowserConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &PresetBrowserConfig::marginKey),
        Fields::member("manualButtonKey", &PresetBrowserConfig::manualButtonKey),
    };

    return table;
}
