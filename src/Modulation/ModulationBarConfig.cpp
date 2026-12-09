/*
  ==============================================================================

    ModulationBarConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulationBarConfig.h"

//==============================================================================

const FieldTable<ModulationBarConfig>& ModulationBarConfig::describeFields()
{
    static const FieldTable<ModulationBarConfig> table {
        Fields::member("chipKey", &ModulationBarConfig::chipKey),
        Fields::member("backgroundKey", &ModulationBarConfig::backgroundKey),
        Fields::member("outlineKey", &ModulationBarConfig::outlineKey),
        Fields::member("chipWidth", &ModulationBarConfig::chipWidth, FieldBounds::nonNegative()),
        Fields::member("chipGap", &ModulationBarConfig::chipGap, FieldBounds::nonNegative()),
        Fields::member("outlineWidth", &ModulationBarConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("outlineRounding", &ModulationBarConfig::outlineRounding, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &ModulationBarConfig::paddingKey),
    };

    return table;
}
