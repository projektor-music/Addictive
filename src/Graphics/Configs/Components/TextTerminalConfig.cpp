/*
  ==============================================================================

    TextTerminalConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TextTerminalConfig.h"

//==============================================================================

const FieldTable<TextTerminalConfig>& TextTerminalConfig::describeFields()
{
    static const FieldTable<TextTerminalConfig> table {
        Fields::member("backgroundKey", &TextTerminalConfig::backgroundKey),
        Fields::member("outlineKey", &TextTerminalConfig::outlineKey),
        Fields::member("textKey", &TextTerminalConfig::textKey),
        Fields::member("highlightKey", &TextTerminalConfig::highlightKey),
        Fields::member("selectionKey", &TextTerminalConfig::selectionKey),
        Fields::member("scrollBarKey", &TextTerminalConfig::scrollBarKey),
        Fields::member("font", &TextTerminalConfig::font),
        Fields::member("textHeight", &TextTerminalConfig::textHeight, FieldBounds::nonNegative()),
        Fields::member("lineSpacing", &TextTerminalConfig::lineSpacing, FieldBounds { 1.0, 10.0 }),
        Fields::member("outlineWidth", &TextTerminalConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &TextTerminalConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &TextTerminalConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &TextTerminalConfig::marginKey),
        Fields::member("paddingKey", &TextTerminalConfig::paddingKey),
    };

    return table;
}
