/*
  ==============================================================================

    NodePopupConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "NodePopupConfig.h"

//==============================================================================

const FieldTable<NodePopupConfig>& NodePopupConfig::describeFields()
{
    static const FieldTable<NodePopupConfig> table {
        Fields::member("panelKey", &NodePopupConfig::panelKey),
        Fields::member("knobKey", &NodePopupConfig::knobKey),
        Fields::member("toggleKey", &NodePopupConfig::toggleKey),
        Fields::member("deleteKey", &NodePopupConfig::deleteKey),
        Fields::member("labelKey", &NodePopupConfig::labelKey),
        Fields::member("width", &NodePopupConfig::width, FieldBounds::nonNegative()),
        Fields::member("rowHeight", &NodePopupConfig::rowHeight, FieldBounds::nonNegative()),
        Fields::member("hoverDelayMs", &NodePopupConfig::hoverDelayMs, FieldBounds::nonNegative()),
    };

    return table;
}
