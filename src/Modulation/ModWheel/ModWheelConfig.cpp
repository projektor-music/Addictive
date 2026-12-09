/*
  ==============================================================================

    ModWheelConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModWheelConfig.h"

//==============================================================================

const FieldTable<ModWheelConfig>& ModWheelConfig::describeFields()
{
    static const FieldTable<ModWheelConfig> table {
        Fields::member("panelKey", &ModWheelConfig::panelKey),
        Fields::member("editorKey", &ModWheelConfig::editorKey),
        Fields::member("markerKey", &ModWheelConfig::markerKey),
        Fields::member("markerDiameter", &ModWheelConfig::markerDiameter, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &ModWheelConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &ModWheelConfig::fixedHeight, FieldBounds::nonNegative()),
    };

    return table;
}
