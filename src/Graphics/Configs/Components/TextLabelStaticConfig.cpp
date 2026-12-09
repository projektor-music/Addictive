/*
  ==============================================================================

    TextLabelStaticConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TextLabelStaticConfig.h"

//==============================================================================

const FieldTable<TextLabelStaticConfig>& TextLabelStaticConfig::describeFields()
{
    static const FieldTable<TextLabelStaticConfig> table {
        Fields::member("textKey", &TextLabelStaticConfig::textKey),
        Fields::member("font", &TextLabelStaticConfig::font),
        Fields::member("textHeight", &TextLabelStaticConfig::textHeight, FieldBounds::nonNegative()),
        Fields::member("italic", &TextLabelStaticConfig::italic),
        Fields::member("justification", &TextLabelStaticConfig::justification),
        Fields::member("fixedWidth", &TextLabelStaticConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &TextLabelStaticConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &TextLabelStaticConfig::marginKey),
        Fields::member("maxLines", &TextLabelStaticConfig::maxLines, FieldBounds { 1.0, 4.0 }),
    };

    return table;
}
