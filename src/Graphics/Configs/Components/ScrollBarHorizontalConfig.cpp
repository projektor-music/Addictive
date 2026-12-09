/*
  ==============================================================================

    ScrollBarHorizontalConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ScrollBarHorizontalConfig.h"

//==============================================================================

const FieldTable<ScrollBarHorizontalConfig>& ScrollBarHorizontalConfig::describeFields()
{
    static const FieldTable<ScrollBarHorizontalConfig> table {
        Fields::member("trackKey", &ScrollBarHorizontalConfig::trackKey),
        Fields::member("thumbKey", &ScrollBarHorizontalConfig::thumbKey),
        Fields::member("barThickness", &ScrollBarHorizontalConfig::barThickness, FieldBounds::nonNegative()),
        Fields::member("cornerRadius", &ScrollBarHorizontalConfig::cornerRadius, FieldBounds::nonNegative()),
        Fields::member("minThumbWidth", &ScrollBarHorizontalConfig::minThumbWidth, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &ScrollBarHorizontalConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &ScrollBarHorizontalConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &ScrollBarHorizontalConfig::marginKey),
        Fields::member("paddingKey", &ScrollBarHorizontalConfig::paddingKey),
        Fields::member("zoomHandleWidth", &ScrollBarHorizontalConfig::zoomHandleWidth, FieldBounds::nonNegative()),
    };

    return table;
}
