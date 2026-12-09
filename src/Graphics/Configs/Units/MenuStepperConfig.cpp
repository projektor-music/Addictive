/*
  ==============================================================================

    MenuStepperConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MenuStepperConfig.h"

//==============================================================================

const FieldTable<MenuStepperConfig>& MenuStepperConfig::describeFields()
{
    static const FieldTable<MenuStepperConfig> table {
        Fields::member("buttonIconKey", &MenuStepperConfig::buttonIconKey),
        Fields::member("menuDropdownKey", &MenuStepperConfig::menuDropdownKey),
        Fields::member("fixedWidth", &MenuStepperConfig::fixedWidth, FieldBounds::nonNegative()),
        Fields::member("fixedHeight", &MenuStepperConfig::fixedHeight, FieldBounds::nonNegative()),
        Fields::member("marginKey", &MenuStepperConfig::marginKey),
    };

    return table;
}
