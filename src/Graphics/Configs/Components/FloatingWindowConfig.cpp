/*
  ==============================================================================

    FloatingWindowConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "FloatingWindowConfig.h"

//==============================================================================

const FieldTable<FloatingWindowConfig>& FloatingWindowConfig::describeFields()
{
    static const FieldTable<FloatingWindowConfig> table {
        Fields::member("panelKey", &FloatingWindowConfig::panelKey),
        Fields::member("defaultWidth", &FloatingWindowConfig::defaultWidth, FieldBounds::nonNegative()),
        Fields::member("defaultHeight", &FloatingWindowConfig::defaultHeight, FieldBounds::nonNegative()),
        Fields::member("minWidth", &FloatingWindowConfig::minWidth, FieldBounds::nonNegative()),
        Fields::member("minHeight", &FloatingWindowConfig::minHeight, FieldBounds::nonNegative()),
        Fields::member("cascadeStep", &FloatingWindowConfig::cascadeStep),
        Fields::member("resizeGripSize", &FloatingWindowConfig::resizeGripSize, FieldBounds::nonNegative()),
        Fields::member("minVisibleTopHeight", &FloatingWindowConfig::minVisibleTopHeight, FieldBounds::nonNegative()),
        Fields::member("menuButtonKey", &FloatingWindowConfig::menuButtonKey),
        Fields::member("menuKey", &FloatingWindowConfig::menuKey),
        Fields::member("detachedStripKey", &FloatingWindowConfig::detachedStripKey),
    };

    return table;
}
