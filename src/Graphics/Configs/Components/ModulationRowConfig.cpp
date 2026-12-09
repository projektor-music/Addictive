/*
  ==============================================================================

    ModulationRowConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulationRowConfig.h"

//==============================================================================

const FieldTable<ModulationRowConfig>& ModulationRowConfig::describeFields()
{
    static const FieldTable<ModulationRowConfig> table {
        Fields::member("sourceNameKey", &ModulationRowConfig::sourceNameKey),
        Fields::member("depthFieldKey", &ModulationRowConfig::depthFieldKey),
        Fields::member("bipolarKey", &ModulationRowConfig::bipolarKey),
        Fields::member("removeKey", &ModulationRowConfig::removeKey),
        Fields::member("accentWidth", &ModulationRowConfig::accentWidth, FieldBounds::nonNegative()),
        Fields::member("depthWidth", &ModulationRowConfig::depthWidth, FieldBounds::nonNegative()),
        Fields::member("bipolarWidth", &ModulationRowConfig::bipolarWidth, FieldBounds::nonNegative()),
        Fields::member("removeWidth", &ModulationRowConfig::removeWidth, FieldBounds::nonNegative()),
        Fields::member("rowHeight", &ModulationRowConfig::rowHeight, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &ModulationRowConfig::paddingKey),
    };

    return table;
}
