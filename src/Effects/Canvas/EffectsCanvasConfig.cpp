/*
  ==============================================================================

    EffectsCanvasConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "EffectsCanvasConfig.h"

//==============================================================================

const FieldTable<EffectsCanvasConfig>& EffectsCanvasConfig::describeFields()
{
    static const FieldTable<EffectsCanvasConfig> table {
        Fields::member("faceKey", &EffectsCanvasConfig::faceKey),
        Fields::member("nodePopupKey", &EffectsCanvasConfig::nodePopupKey),
        Fields::member("addMenuKey", &EffectsCanvasConfig::addMenuKey),
        Fields::member("fitButtonKey", &EffectsCanvasConfig::fitButtonKey),
        Fields::member("backgroundKey", &EffectsCanvasConfig::backgroundKey),
        Fields::member("cableKey", &EffectsCanvasConfig::cableKey),
        Fields::member("cableSilencedKey", &EffectsCanvasConfig::cableSilencedKey),
        Fields::member("cableSoloedKey", &EffectsCanvasConfig::cableSoloedKey),
        Fields::member("cableDeleteKey", &EffectsCanvasConfig::cableDeleteKey),
        Fields::member("marqueeKey", &EffectsCanvasConfig::marqueeKey),
        Fields::member("toastKey", &EffectsCanvasConfig::toastKey),
        Fields::member("cableWidth", &EffectsCanvasConfig::cableWidth, FieldBounds::nonNegative()),
        Fields::member("fitButtonSize", &EffectsCanvasConfig::fitButtonSize, FieldBounds::nonNegative()),
        Fields::member("fitMargin", &EffectsCanvasConfig::fitMargin, FieldBounds::nonNegative()),
        Fields::member("toastMs", &EffectsCanvasConfig::toastMs, FieldBounds::nonNegative()),
    };

    return table;
}
