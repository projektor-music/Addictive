/*
  ==============================================================================

    ModulationChipConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulationChipConfig.h"

//==============================================================================

const FieldTable<ModulationChipConfig>& ModulationChipConfig::describeFields()
{
    static const FieldTable<ModulationChipConfig> table {
        Fields::member("textKey", &ModulationChipConfig::textKey),
        Fields::member("font", &ModulationChipConfig::font),
        Fields::member("textHeight", &ModulationChipConfig::textHeight, FieldBounds::nonNegative()),
        Fields::member("outlineWidth", &ModulationChipConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("outlineRounding", &ModulationChipConfig::outlineRounding),
        Fields::member("armedOpacity", &ModulationChipConfig::armedOpacity),
        Fields::member("restOpacity", &ModulationChipConfig::restOpacity),
        Fields::member("hoverBoost", &ModulationChipConfig::hoverBoost),
        Fields::member("menuDropdownKey", &ModulationChipConfig::menuDropdownKey),
        Fields::member("fixedWidth", &ModulationChipConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &ModulationChipConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &ModulationChipConfig::marginKey),
    };

    return table;
}
