/*
  ==============================================================================

    WaveformMeasuredViewConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "WaveformMeasuredViewConfig.h"

//==============================================================================

const FieldTable<WaveformMeasuredViewConfig>& WaveformMeasuredViewConfig::describeFields()
{
    static const FieldTable<WaveformMeasuredViewConfig> table {
        Fields::member("traceKey", &WaveformMeasuredViewConfig::traceKey),
        Fields::member("traceThickness", &WaveformMeasuredViewConfig::traceThickness, FieldBounds::nonNegative()),
        Fields::member("refreshHz", &WaveformMeasuredViewConfig::refreshHz),
        Fields::member("hysteresisFraction", &WaveformMeasuredViewConfig::hysteresisFraction),
        Fields::member("defaultWindowMilliseconds", &WaveformMeasuredViewConfig::defaultWindowMilliseconds),
    };

    return table;
}
