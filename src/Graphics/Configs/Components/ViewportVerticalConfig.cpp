/*
  ==============================================================================

    ViewportVerticalConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ViewportVerticalConfig.h"

//==============================================================================

const FieldTable<ViewportVerticalConfig>& ViewportVerticalConfig::describeFields()
{
    static const FieldTable<ViewportVerticalConfig> table {
        Fields::member("scrollAmount", &ViewportVerticalConfig::scrollAmount),
        Fields::member("fixedWidth", &ViewportVerticalConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &ViewportVerticalConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &ViewportVerticalConfig::marginKey),
        Fields::member("paddingKey", &ViewportVerticalConfig::paddingKey),
    };

    return table;
}
