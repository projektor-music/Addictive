/*
  ==============================================================================

    AhdsrConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "AhdsrConfig.h"

//==============================================================================

const FieldTable<AhdsrConfig>& AhdsrConfig::describeFields()
{
    static const FieldTable<AhdsrConfig> table {
        Fields::member("panelKey", &AhdsrConfig::panelKey),
        Fields::member("graphKey", &AhdsrConfig::graphKey),
        Fields::member("knobKey", &AhdsrConfig::knobKey),
        Fields::member("timeFieldKey", &AhdsrConfig::timeFieldKey),
        Fields::member("sustainFieldKey", &AhdsrConfig::sustainFieldKey),
        Fields::member("descriptorKey", &AhdsrConfig::descriptorKey),
        Fields::member("scrollBarKey", &AhdsrConfig::scrollBarKey),
        Fields::member("graphHeightRatio", &AhdsrConfig::graphHeightRatio, FieldBounds::nonNegative()),
        Fields::member("stageNameHeight", &AhdsrConfig::stageNameHeight, FieldBounds::nonNegative()),
        Fields::member("stageValueHeight", &AhdsrConfig::stageValueHeight, FieldBounds::nonNegative()),
        Fields::member("scrollBarHeight", &AhdsrConfig::scrollBarHeight, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &AhdsrConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &AhdsrConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &AhdsrConfig::paddingKey),
    };

    return table;
}
