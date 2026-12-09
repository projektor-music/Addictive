/*
  ==============================================================================

    EdgeConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "EdgeConfig.h"

//==============================================================================

const FieldTable<EdgeConfig>& EdgeConfig::describeFields()
{
    static const FieldTable<EdgeConfig> table {
        Fields::member("top", &EdgeConfig::top, FieldBounds::nonNegative()),
        Fields::member("right", &EdgeConfig::right, FieldBounds::nonNegative()),
        Fields::member("bottom", &EdgeConfig::bottom, FieldBounds::nonNegative()),
        Fields::member("left", &EdgeConfig::left, FieldBounds::nonNegative()),
    };

    return table;
}
