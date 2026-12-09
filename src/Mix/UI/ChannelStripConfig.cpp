/*
  ==============================================================================

    ChannelStripConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ChannelStripConfig.h"

//==============================================================================

const FieldTable<ChannelStripConfig>& ChannelStripConfig::describeFields()
{
    static const FieldTable<ChannelStripConfig> table {
        Fields::member("faderKey", &ChannelStripConfig::faderKey),
        Fields::member("knobKey", &ChannelStripConfig::knobKey),
        Fields::member("panKnobKey", &ChannelStripConfig::panKnobKey),
        Fields::member("readoutKey", &ChannelStripConfig::readoutKey),
        Fields::member("titleKey", &ChannelStripConfig::titleKey),
        Fields::member("labelKey", &ChannelStripConfig::labelKey),
        Fields::member("toggleKey", &ChannelStripConfig::toggleKey),
        Fields::member("backgroundKey", &ChannelStripConfig::backgroundKey),
        Fields::member("outlineKey", &ChannelStripConfig::outlineKey),
        Fields::member("meterKey", &ChannelStripConfig::meterKey),
        Fields::member("padding", &ChannelStripConfig::padding),
        Fields::member("columnWidth", &ChannelStripConfig::columnWidth),
        Fields::member("knobHeight", &ChannelStripConfig::knobHeight),
        Fields::member("labelHeight", &ChannelStripConfig::labelHeight),
        Fields::member("readoutHeight", &ChannelStripConfig::readoutHeight),
        Fields::member("toggleHeight", &ChannelStripConfig::toggleHeight),
        Fields::member("titleHeight", &ChannelStripConfig::titleHeight),
        Fields::member("rowGap", &ChannelStripConfig::rowGap),
        Fields::member("meterWidth", &ChannelStripConfig::meterWidth),
        Fields::member("meterGap", &ChannelStripConfig::meterGap),
        Fields::member("topGap", &ChannelStripConfig::topGap),
        Fields::member("faderHeight", &ChannelStripConfig::faderHeight),
        Fields::member("volumeColumnWidth", &ChannelStripConfig::volumeColumnWidth),
        Fields::member("stripWidth", &ChannelStripConfig::stripWidth),
    };

    return table;
}
