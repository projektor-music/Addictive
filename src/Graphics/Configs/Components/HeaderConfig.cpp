/*
  ==============================================================================

    HeaderConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HeaderConfig.h"

//==============================================================================

const FieldTable<HeaderConfig>& HeaderConfig::describeFields()
{
    static const FieldTable<HeaderConfig> table {
        Fields::member("closeButtonKey", &HeaderConfig::closeButtonKey),
        Fields::member("minimizeButtonKey", &HeaderConfig::minimizeButtonKey),
        Fields::member("presetBrowserKey", &HeaderConfig::presetBrowserKey),
        Fields::member("popOutButtonKey", &HeaderConfig::popOutButtonKey),
        Fields::member("name", &HeaderConfig::name),
        Fields::member("textKey", &HeaderConfig::textKey),
        Fields::member("outlineMainKey", &HeaderConfig::outlineMainKey),
        Fields::member("outlineAccentKey", &HeaderConfig::outlineAccentKey),
        Fields::member("italic", &HeaderConfig::italic),
        Fields::member("textHeightRatio", &HeaderConfig::textHeightRatio, FieldBounds::nonNegative()),
        Fields::member("textOffset", &HeaderConfig::textOffset),
        Fields::member("height", &HeaderConfig::height, FieldBounds::nonNegative()),
        Fields::member("fixedWidth", &HeaderConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &HeaderConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("buttonStripClearance", &HeaderConfig::buttonStripClearance),
    };

    return table;
}
