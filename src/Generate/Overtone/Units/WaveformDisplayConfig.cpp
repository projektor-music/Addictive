/*
  ==============================================================================

    WaveformDisplayConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "WaveformDisplayConfig.h"

//==============================================================================

const FieldTable<WaveformDisplayConfig>& WaveformDisplayConfig::describeFields()
{
    static const FieldTable<WaveformDisplayConfig> table {
        Fields::member("panelKey", &WaveformDisplayConfig::panelKey),
        Fields::member("computedViewKey", &WaveformDisplayConfig::computedViewKey),
        Fields::member("viewButtonKey", &WaveformDisplayConfig::viewButtonKey),
        Fields::member("menuKey", &WaveformDisplayConfig::menuKey),
        Fields::member("viewButtonSize", &WaveformDisplayConfig::viewButtonSize, FieldBounds::nonNegative()),
        Fields::member("measuredViewKey", &WaveformDisplayConfig::measuredViewKey),
        Fields::member("labelKey", &WaveformDisplayConfig::labelKey),
        Fields::member("labelFont", &WaveformDisplayConfig::labelFont),
        Fields::member("labelHeight", &WaveformDisplayConfig::labelHeight, FieldBounds::nonNegative()),
        Fields::member("timeOptionsMilliseconds", &WaveformDisplayConfig::timeOptionsMilliseconds),
        Fields::member("spectrumViewKey", &WaveformDisplayConfig::spectrumViewKey),
        Fields::member("captionKey", &WaveformDisplayConfig::captionKey),
        Fields::member("scaleCaptionWidth", &WaveformDisplayConfig::scaleCaptionWidth, FieldBounds::nonNegative()),
        Fields::member("scaleMenuWidth", &WaveformDisplayConfig::scaleMenuWidth, FieldBounds::nonNegative()),
        Fields::member("timeCaptionWidth", &WaveformDisplayConfig::timeCaptionWidth, FieldBounds::nonNegative()),
        Fields::member("timeMenuWidth", &WaveformDisplayConfig::timeMenuWidth, FieldBounds::nonNegative()),
        Fields::member("controlGap", &WaveformDisplayConfig::controlGap, FieldBounds::nonNegative()),
        Fields::member("labelInset", &WaveformDisplayConfig::labelInset, FieldBounds::nonNegative()),
    };

    return table;
}
