/*
  ==============================================================================

    OutputSectionConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "OutputSectionConfig.h"

//==============================================================================

const FieldTable<OutputSectionConfig>& OutputSectionConfig::describeFields()
{
    static const FieldTable<OutputSectionConfig> table {
        Fields::member("panelKey", &OutputSectionConfig::panelKey),
        Fields::member("knobKey", &OutputSectionConfig::knobKey),
        Fields::member("valueKey", &OutputSectionConfig::valueKey),
        Fields::member("descriptorKey", &OutputSectionConfig::descriptorKey),
        Fields::member("toggleKey", &OutputSectionConfig::toggleKey),
        Fields::member("labelHeight", &OutputSectionConfig::labelHeight, FieldBounds::nonNegative()),
        Fields::member("knobHeight", &OutputSectionConfig::knobHeight, FieldBounds::nonNegative()),
        Fields::member("valueHeight", &OutputSectionConfig::valueHeight, FieldBounds::nonNegative()),
        Fields::member("toggleHeight", &OutputSectionConfig::toggleHeight, FieldBounds::nonNegative()),
        Fields::member("controlWidth", &OutputSectionConfig::controlWidth, FieldBounds::nonNegative()),
        Fields::member("toggleSpacing", &OutputSectionConfig::toggleSpacing, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &OutputSectionConfig::paddingKey),
        Fields::member("clipPanelKey", &OutputSectionConfig::clipPanelKey),
        Fields::member("clipToggleHeight", &OutputSectionConfig::clipToggleHeight, FieldBounds::nonNegative()),
        Fields::member("clipPanelPaddingKey", &OutputSectionConfig::clipPanelPaddingKey),
    };

    return table;
}
