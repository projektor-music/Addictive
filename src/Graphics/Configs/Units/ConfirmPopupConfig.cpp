/*
  ==============================================================================

    ConfirmPopupConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ConfirmPopupConfig.h"

//==============================================================================

const FieldTable<ConfirmPopupConfig>& ConfirmPopupConfig::describeFields()
{
    static const FieldTable<ConfirmPopupConfig> table {
        Fields::member("backdropKey", &ConfirmPopupConfig::backdropKey),
        Fields::member("backdropOpacity", &ConfirmPopupConfig::backdropOpacity, FieldBounds { 0.0, 1.0 }),
        Fields::member("backgroundKey", &ConfirmPopupConfig::backgroundKey),
        Fields::member("outlineKey", &ConfirmPopupConfig::outlineKey),
        Fields::member("messageKey", &ConfirmPopupConfig::messageKey),
        Fields::member("buttonKey", &ConfirmPopupConfig::buttonKey),
        Fields::member("outlineWidth", &ConfirmPopupConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("boxWidth", &ConfirmPopupConfig::boxWidth, FieldBounds::nonNegative()),
        Fields::member("boxHeight", &ConfirmPopupConfig::boxHeight, FieldBounds::nonNegative()),
        Fields::member("buttonWidth", &ConfirmPopupConfig::buttonWidth, FieldBounds::nonNegative()),
        Fields::member("buttonHeight", &ConfirmPopupConfig::buttonHeight, FieldBounds::nonNegative()),
        Fields::member("buttonGap", &ConfirmPopupConfig::buttonGap, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &ConfirmPopupConfig::paddingKey),
    };

    return table;
}
