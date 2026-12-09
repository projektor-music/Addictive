/*
  ==============================================================================

    MusicalScaleConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MusicalScaleConfig.h"

//==============================================================================

const FieldTable<MusicalScaleConfig>& MusicalScaleConfig::describeFields()
{
    static const FieldTable<MusicalScaleConfig> table {
        Fields::member("menuKey", &MusicalScaleConfig::menuKey),
        Fields::member("descriptorKey", &MusicalScaleConfig::descriptorKey),
        Fields::member("toggleKey", &MusicalScaleConfig::toggleKey),
        Fields::member("backgroundKey", &MusicalScaleConfig::backgroundKey),
        Fields::member("outlineKey", &MusicalScaleConfig::outlineKey),
        Fields::member("fixedWidth", &MusicalScaleConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &MusicalScaleConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &MusicalScaleConfig::paddingKey),
    };

    return table;
}
