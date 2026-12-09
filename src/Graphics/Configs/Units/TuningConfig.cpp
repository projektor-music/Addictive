/*
  ==============================================================================

    TuningConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TuningConfig.h"

//==============================================================================

const FieldTable<TuningConfig>& TuningConfig::describeFields()
{
    static const FieldTable<TuningConfig> table {
        Fields::member("fieldKey", &TuningConfig::fieldKey),
        Fields::member("octaveFieldKey", &TuningConfig::octaveFieldKey),
        Fields::member("descriptorKey", &TuningConfig::descriptorKey),
        Fields::member("backgroundKey", &TuningConfig::backgroundKey),
        Fields::member("outlineKey", &TuningConfig::outlineKey),
        Fields::member("fixedWidth", &TuningConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &TuningConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &TuningConfig::paddingKey),
    };

    return table;
}
