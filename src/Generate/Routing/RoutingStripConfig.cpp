/*
  ==============================================================================

    RoutingStripConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "RoutingStripConfig.h"

//==============================================================================

const FieldTable<RoutingStripConfig>& RoutingStripConfig::describeFields()
{
    static const FieldTable<RoutingStripConfig> table {
        Fields::member("slotBackgroundKey", &RoutingStripConfig::slotBackgroundKey),
        Fields::member("slotOutlineKey", &RoutingStripConfig::slotOutlineKey),
        Fields::member("slotTextKey", &RoutingStripConfig::slotTextKey),
        Fields::member("focusKey", &RoutingStripConfig::focusKey),
        Fields::member("cableKey", &RoutingStripConfig::cableKey),
        Fields::member("cableDeleteKey", &RoutingStripConfig::cableDeleteKey),
        Fields::member("nodeKey", &RoutingStripConfig::nodeKey),
        Fields::member("dotKey", &RoutingStripConfig::dotKey),
        Fields::member("nodeSize", &RoutingStripConfig::nodeSize),
        Fields::member("bridgeWidth", &RoutingStripConfig::bridgeWidth),
        Fields::member("dotColumnWidth", &RoutingStripConfig::dotColumnWidth),
        Fields::member("slotWidth", &RoutingStripConfig::slotWidth),
        Fields::member("slotHeight", &RoutingStripConfig::slotHeight),
        Fields::member("slotGap", &RoutingStripConfig::slotGap),
        Fields::member("dotSize", &RoutingStripConfig::dotSize),
        Fields::member("dotGap", &RoutingStripConfig::dotGap),
        Fields::member("rightGap", &RoutingStripConfig::rightGap),
        Fields::member("cableWidth", &RoutingStripConfig::cableWidth),
        Fields::member("slotOutlineWidth", &RoutingStripConfig::slotOutlineWidth),
    };

    return table;
}
