/*
  ==============================================================================

    AhdsrGraphConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "AhdsrGraphConfig.h"

//==============================================================================

const FieldTable<AhdsrGraphConfig>& AhdsrGraphConfig::describeFields()
{
    static const FieldTable<AhdsrGraphConfig> table {
        Fields::member("backgroundKey", &AhdsrGraphConfig::backgroundKey),
        Fields::member("outlineKey", &AhdsrGraphConfig::outlineKey),
        Fields::member("curveKey", &AhdsrGraphConfig::curveKey),
        Fields::member("handleKey", &AhdsrGraphConfig::handleKey),
        Fields::member("tensionHandleKey", &AhdsrGraphConfig::tensionHandleKey),
        Fields::member("fitButtonKey", &AhdsrGraphConfig::fitButtonKey),
        Fields::member("outlineWidth", &AhdsrGraphConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("curveThickness", &AhdsrGraphConfig::curveThickness, FieldBounds::nonNegative()),
        Fields::member("curveFillOpacity", &AhdsrGraphConfig::curveFillOpacity),
        Fields::member("handleRadius", &AhdsrGraphConfig::handleRadius, FieldBounds::nonNegative()),
        Fields::member("tensionHandleRadius", &AhdsrGraphConfig::tensionHandleRadius, FieldBounds::nonNegative()),
        Fields::member("grabRadius", &AhdsrGraphConfig::grabRadius, FieldBounds::nonNegative()),
        Fields::member("minTensionStageWidth", &AhdsrGraphConfig::minTensionStageWidth, FieldBounds::nonNegative()),
        Fields::member("sustainPlateauWidth", &AhdsrGraphConfig::sustainPlateauWidth, FieldBounds::nonNegative()),
        Fields::member("defaultVisibleMs", &AhdsrGraphConfig::defaultVisibleMs),
        Fields::member("minEnvelopeWidthFraction", &AhdsrGraphConfig::minEnvelopeWidthFraction, FieldBounds::nonNegative()),
        Fields::member("fitButtonSize", &AhdsrGraphConfig::fitButtonSize, FieldBounds::nonNegative()),
        Fields::member("marginKey", &AhdsrGraphConfig::marginKey),
        Fields::member("paddingKey", &AhdsrGraphConfig::paddingKey),
    };

    return table;
}
