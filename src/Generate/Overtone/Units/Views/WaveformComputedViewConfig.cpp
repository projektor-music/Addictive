/*
  ==============================================================================

    WaveformComputedViewConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "WaveformComputedViewConfig.h"

//==============================================================================

const FieldTable<WaveformComputedViewConfig>& WaveformComputedViewConfig::describeFields()
{
    static const FieldTable<WaveformComputedViewConfig> table {
        Fields::member("traceKey", &WaveformComputedViewConfig::traceKey),
        Fields::member("traceThickness", &WaveformComputedViewConfig::traceThickness, FieldBounds::nonNegative()),
        Fields::member("bandOpacity", &WaveformComputedViewConfig::bandOpacity),
        Fields::member("phaseLineKey", &WaveformComputedViewConfig::phaseLineKey),
        Fields::member("phaseLineThickness", &WaveformComputedViewConfig::phaseLineThickness, FieldBounds::nonNegative()),
    };

    return table;
}
