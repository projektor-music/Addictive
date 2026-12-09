/*
  ==============================================================================

    InsertSlotConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "InsertSlotConfig.h"

//==============================================================================

const FieldTable<InsertSlotConfig>& InsertSlotConfig::describeFields()
{
    static const FieldTable<InsertSlotConfig> table {
        Fields::member("panelKey", &InsertSlotConfig::panelKey),
        Fields::member("pickerKey", &InsertSlotConfig::pickerKey),
        Fields::member("toggleKey", &InsertSlotConfig::toggleKey),
        Fields::member("depthKey", &InsertSlotConfig::depthKey),
        Fields::member("disabledKey", &InsertSlotConfig::disabledKey),
        Fields::member("dummyKey", &InsertSlotConfig::dummyKey),
        Fields::member("toggleWidth", &InsertSlotConfig::toggleWidth, FieldBounds::nonNegative()),
        Fields::member("depthHeight", &InsertSlotConfig::depthHeight, FieldBounds::nonNegative()),
        Fields::member("previewMinHeight", &InsertSlotConfig::previewMinHeight, FieldBounds::nonNegative()),
        Fields::member("columnGap", &InsertSlotConfig::columnGap, FieldBounds::nonNegative()),
        Fields::member("previewGap", &InsertSlotConfig::previewGap, FieldBounds::nonNegative()),
        Fields::member("dummyPlusSize", &InsertSlotConfig::dummyPlusSize, FieldBounds::nonNegative()),
        Fields::member("dummySquareSize", &InsertSlotConfig::dummySquareSize, FieldBounds::nonNegative()),
        Fields::member("popOutButtonKey", &InsertSlotConfig::popOutButtonKey),
        Fields::member("menuButtonKey", &InsertSlotConfig::menuButtonKey),
        Fields::member("paddingKey", &InsertSlotConfig::paddingKey),
    };

    return table;
}
