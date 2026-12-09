/*
  ==============================================================================

    SpectrumMeasuredViewConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "SpectrumMeasuredViewConfig.h"

//==============================================================================

const FieldTable<SpectrumMeasuredViewConfig>& SpectrumMeasuredViewConfig::describeFields()
{
    static const FieldTable<SpectrumMeasuredViewConfig> table {
        Fields::member("traceKey", &SpectrumMeasuredViewConfig::traceKey),
        Fields::member("traceThickness", &SpectrumMeasuredViewConfig::traceThickness, FieldBounds::nonNegative()),
        Fields::member("gridKey", &SpectrumMeasuredViewConfig::gridKey),
        Fields::member("gridThickness", &SpectrumMeasuredViewConfig::gridThickness, FieldBounds::nonNegative()),
        Fields::member("axisTextKey", &SpectrumMeasuredViewConfig::axisTextKey),
        Fields::member("axisFont", &SpectrumMeasuredViewConfig::axisFont),
        Fields::member("axisTextHeight", &SpectrumMeasuredViewConfig::axisTextHeight, FieldBounds::nonNegative()),
        Fields::member("refreshHz", &SpectrumMeasuredViewConfig::refreshHz),
        Fields::member("attackMilliseconds", &SpectrumMeasuredViewConfig::attackMilliseconds),
        Fields::member("decayMilliseconds", &SpectrumMeasuredViewConfig::decayMilliseconds),
        Fields::member("floorDb", &SpectrumMeasuredViewConfig::floorDb),
        Fields::member("minFrequencyHz", &SpectrumMeasuredViewConfig::minFrequencyHz),
        Fields::member("maxFrequencyHz", &SpectrumMeasuredViewConfig::maxFrequencyHz),
        Fields::member("decibelGridInterval", &SpectrumMeasuredViewConfig::decibelGridInterval),
    };

    return table;
}
