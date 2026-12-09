/*
  ==============================================================================

    ConsoleConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ConsoleConfig.h"

//==============================================================================

const FieldTable<ConsoleConfig>& ConsoleConfig::describeFields()
{
    static const FieldTable<ConsoleConfig> table {
        Fields::member("backgroundKey", &ConsoleConfig::backgroundKey),
        Fields::member("headerBackgroundKey", &ConsoleConfig::headerBackgroundKey),
        Fields::member("terminalKey", &ConsoleConfig::terminalKey),
        Fields::member("menuButtonKey", &ConsoleConfig::menuButtonKey),
        Fields::member("menuDropdownKey", &ConsoleConfig::menuDropdownKey),
        Fields::member("completionDropdownKey", &ConsoleConfig::completionDropdownKey),
        Fields::member("completionRows", &ConsoleConfig::completionRows, FieldBounds::nonNegative()),
        Fields::member("entryKey", &ConsoleConfig::entryKey),
        Fields::member("sendButtonKey", &ConsoleConfig::sendButtonKey),
        Fields::member("headerHeight", &ConsoleConfig::headerHeight, FieldBounds::nonNegative()),
        Fields::member("rowHeight", &ConsoleConfig::rowHeight, FieldBounds::nonNegative()),
        Fields::member("osWindowWidth", &ConsoleConfig::osWindowWidth, FieldBounds::nonNegative()),
        Fields::member("osWindowHeight", &ConsoleConfig::osWindowHeight, FieldBounds::nonNegative()),
        Fields::member("paddingKey", &ConsoleConfig::paddingKey),
    };

    return table;
}
