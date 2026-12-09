/*
  ==============================================================================

    VoiceSectionConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "VoiceSectionConfig.h"

//==============================================================================

const FieldTable<VoiceSectionConfig>& VoiceSectionConfig::describeFields()
{
    static const FieldTable<VoiceSectionConfig> table {
        Fields::member("captionKey", &VoiceSectionConfig::captionKey),
        Fields::member("valueKey", &VoiceSectionConfig::valueKey),
        Fields::member("toggleKey", &VoiceSectionConfig::toggleKey),
        Fields::member("modeKey", &VoiceSectionConfig::modeKey),
        Fields::member("keyboardKey", &VoiceSectionConfig::keyboardKey),
        Fields::member("keyboardBoxBackgroundKey", &VoiceSectionConfig::keyboardBoxBackgroundKey),
        Fields::member("keyboardBoxOutlineKey", &VoiceSectionConfig::keyboardBoxOutlineKey),
        Fields::member("captionWidth", &VoiceSectionConfig::captionWidth, FieldBounds::nonNegative()),
        Fields::member("valueWidth", &VoiceSectionConfig::valueWidth, FieldBounds::nonNegative()),
        Fields::member("toggleWidth", &VoiceSectionConfig::toggleWidth, FieldBounds::nonNegative()),
        Fields::member("rowHeight", &VoiceSectionConfig::rowHeight, FieldBounds::nonNegative()),
        Fields::member("rowGap", &VoiceSectionConfig::rowGap, FieldBounds::nonNegative()),
        Fields::member("keyboardBoxInset", &VoiceSectionConfig::keyboardBoxInset, FieldBounds::nonNegative()),
        Fields::member("captionIndent", &VoiceSectionConfig::captionIndent, FieldBounds::nonNegative()),
        Fields::member("keyboardBoxOutlineWidth", &VoiceSectionConfig::keyboardBoxOutlineWidth, FieldBounds::nonNegative()),
        Fields::member("keyboardBoxRounding", &VoiceSectionConfig::keyboardBoxRounding, FieldBounds::nonNegative()),
    };

    return table;
}
