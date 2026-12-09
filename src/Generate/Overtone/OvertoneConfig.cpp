/*
  ==============================================================================

    OvertoneConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "OvertoneConfig.h"

//==============================================================================

const FieldTable<OvertoneConfig>& OvertoneConfig::describeFields()
{
    static const FieldTable<OvertoneConfig> table {
        Fields::member("panelKey", &OvertoneConfig::panelKey),
        Fields::member("topRowNumerator", &OvertoneConfig::topRowNumerator),
        Fields::member("topRowDenominator", &OvertoneConfig::topRowDenominator),
        Fields::member("arrowThickness", &OvertoneConfig::arrowThickness, FieldBounds::nonNegative()),
        Fields::member("arrowLength", &OvertoneConfig::arrowLength),
        Fields::member("arrowWidth", &OvertoneConfig::arrowWidth, FieldBounds::nonNegative()),
        Fields::member("arrowGap", &OvertoneConfig::arrowGap, FieldBounds::nonNegative()),
        Fields::member("arrowKey", &OvertoneConfig::arrowKey),
        Fields::member("dividerKey", &OvertoneConfig::dividerKey),
    };

    return table;
}
