/*
  ==============================================================================

    TextLabelDraggableConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TextLabelDraggableConfig.h"

//==============================================================================

const FieldTable<TextLabelDraggableConfig>& TextLabelDraggableConfig::describeFields()
{
    static const FieldTable<TextLabelDraggableConfig> table {
        Fields::member("backgroundKey", &TextLabelDraggableConfig::backgroundKey),
        Fields::member("outlineKey", &TextLabelDraggableConfig::outlineKey),
        Fields::member("valueDisplayKey", &TextLabelDraggableConfig::valueDisplayKey),
        Fields::member("font", &TextLabelDraggableConfig::font),
        Fields::member("textHeight", &TextLabelDraggableConfig::textHeight, FieldBounds::nonNegative()),
        Fields::member("outlineWidth", &TextLabelDraggableConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("sensitivity", &TextLabelDraggableConfig::sensitivity),
        Fields::member("fixedWidth", &TextLabelDraggableConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &TextLabelDraggableConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &TextLabelDraggableConfig::marginKey),
        Fields::member("dragSkewExponent", &TextLabelDraggableConfig::dragSkewExponent),
    };

    return table;
}
