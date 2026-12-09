/*
  ==============================================================================

    TextEntryConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TextEntryConfig.h"

//==============================================================================

const FieldTable<TextEntryConfig>& TextEntryConfig::describeFields()
{
    static const FieldTable<TextEntryConfig> table {
        Fields::member("backgroundKey", &TextEntryConfig::backgroundKey),
        Fields::member("outlineKey", &TextEntryConfig::outlineKey),
        Fields::member("textKey", &TextEntryConfig::textKey),
        Fields::member("caretKey", &TextEntryConfig::caretKey),
        Fields::member("selectionKey", &TextEntryConfig::selectionKey),
        Fields::member("font", &TextEntryConfig::font),
        Fields::member("textHeight", &TextEntryConfig::textHeight, FieldBounds::nonNegative()),
        Fields::member("outlineWidth", &TextEntryConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &TextEntryConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &TextEntryConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &TextEntryConfig::marginKey),
        Fields::member("paddingKey", &TextEntryConfig::paddingKey),
    };

    return table;
}
