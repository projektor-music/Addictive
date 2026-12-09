/*
  ==============================================================================

    KeyboardStripConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "KeyboardStripConfig.h"

//==============================================================================

const FieldTable<KeyboardStripConfig>& KeyboardStripConfig::describeFields()
{
    static const FieldTable<KeyboardStripConfig> table {
        Fields::member("backgroundKey", &KeyboardStripConfig::backgroundKey),
        Fields::member("outlineKey", &KeyboardStripConfig::outlineKey),
        Fields::member("whiteKeyKey", &KeyboardStripConfig::whiteKeyKey),
        Fields::member("blackKeyKey", &KeyboardStripConfig::blackKeyKey),
        Fields::member("scaleMarkerKey", &KeyboardStripConfig::scaleMarkerKey),
        Fields::member("keyOutlineKey", &KeyboardStripConfig::keyOutlineKey),
        Fields::member("scaleMenuKey", &KeyboardStripConfig::scaleMenuKey),
        Fields::member("whiteKeyWidth", &KeyboardStripConfig::whiteKeyWidth, FieldBounds::nonNegative()),
        Fields::member("blackKeyWidth", &KeyboardStripConfig::blackKeyWidth, FieldBounds::nonNegative()),
        Fields::member("blackKeyHeightRatio", &KeyboardStripConfig::blackKeyHeightRatio, FieldBounds { 0.0, 1.0 }),
        Fields::member("scaleMarkerHeight", &KeyboardStripConfig::scaleMarkerHeight, FieldBounds::nonNegative()),
        Fields::member("lowestNote", &KeyboardStripConfig::lowestNote, FieldBounds { 0.0, 127.0 }),
        Fields::member("wheelSectionWidth", &KeyboardStripConfig::wheelSectionWidth, FieldBounds::nonNegative()),
        Fields::member("voiceSectionWidth", &KeyboardStripConfig::voiceSectionWidth, FieldBounds::nonNegative()),
        Fields::member("scaleSectionWidth", &KeyboardStripConfig::scaleSectionWidth, FieldBounds::nonNegative()),
        Fields::member("wheelKey", &KeyboardStripConfig::wheelKey),
        Fields::member("rangeLabelKey", &KeyboardStripConfig::rangeLabelKey),
        Fields::member("wheelWidth", &KeyboardStripConfig::wheelWidth, FieldBounds::nonNegative()),
        Fields::member("wheelGap", &KeyboardStripConfig::wheelGap, FieldBounds::nonNegative()),
        Fields::member("rangeLabelWidth", &KeyboardStripConfig::rangeLabelWidth, FieldBounds::nonNegative()),
        Fields::member("rangeLabelHeight", &KeyboardStripConfig::rangeLabelHeight, FieldBounds::nonNegative()),
        Fields::member("voiceSectionKey", &KeyboardStripConfig::voiceSectionKey),
        Fields::member("scaleCaptionKey", &KeyboardStripConfig::scaleCaptionKey),
        Fields::member("sectionGap", &KeyboardStripConfig::sectionGap, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &KeyboardStripConfig::paddingKey),
    };

    return table;
}
