/*
  ==============================================================================

    HarmonicGlobalsConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HarmonicGlobalsConfig.h"

//==============================================================================

const FieldTable<HarmonicGlobalsConfig>& HarmonicGlobalsConfig::describeFields()
{
    static const FieldTable<HarmonicGlobalsConfig> table {
        Fields::member("panelKey", &HarmonicGlobalsConfig::panelKey),
        Fields::member("valueKey", &HarmonicGlobalsConfig::valueKey),
        Fields::member("countValueKey", &HarmonicGlobalsConfig::countValueKey),
        Fields::member("descriptorKey", &HarmonicGlobalsConfig::descriptorKey),
        Fields::member("labelHeight", &HarmonicGlobalsConfig::labelHeight, FieldBounds::nonNegative()),
        Fields::member("valueHeight", &HarmonicGlobalsConfig::valueHeight, FieldBounds::nonNegative()),
        Fields::member("columnGap", &HarmonicGlobalsConfig::columnGap, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &HarmonicGlobalsConfig::paddingKey),
    };

    return table;
}
