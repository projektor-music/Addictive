/*
  ==============================================================================

    ViewportHorizontalConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ViewportHorizontalConfig.h"

//==============================================================================

const FieldTable<ViewportHorizontalConfig>& ViewportHorizontalConfig::describeFields()
{
    static const FieldTable<ViewportHorizontalConfig> table {
        Fields::member("scrollAmount", &ViewportHorizontalConfig::scrollAmount),
        Fields::member("fixedWidth", &ViewportHorizontalConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &ViewportHorizontalConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &ViewportHorizontalConfig::marginKey),
        Fields::member("paddingKey", &ViewportHorizontalConfig::paddingKey),
    };

    return table;
}
