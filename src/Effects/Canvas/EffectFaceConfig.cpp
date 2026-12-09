/*
  ==============================================================================

    EffectFaceConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "EffectFaceConfig.h"

//==============================================================================

const FieldTable<EffectFaceConfig>& EffectFaceConfig::describeFields()
{
    static const FieldTable<EffectFaceConfig> table {
        Fields::member("panelKey", &EffectFaceConfig::panelKey),
        Fields::member("knobKey", &EffectFaceConfig::knobKey),
        Fields::member("knobLabelKey", &EffectFaceConfig::knobLabelKey),
        Fields::member("bypassKey", &EffectFaceConfig::bypassKey),
        Fields::member("nodeInputKey", &EffectFaceConfig::nodeInputKey),
        Fields::member("nodeOutputKey", &EffectFaceConfig::nodeOutputKey),
        Fields::member("nodeHoverKey", &EffectFaceConfig::nodeHoverKey),
        Fields::member("selectionKey", &EffectFaceConfig::selectionKey),
        Fields::member("visualizerBackgroundKey", &EffectFaceConfig::visualizerBackgroundKey),
        Fields::member("visualizerTraceKey", &EffectFaceConfig::visualizerTraceKey),
        Fields::member("visualizerGridKey", &EffectFaceConfig::visualizerGridKey),
        Fields::member("visualizerTextKey", &EffectFaceConfig::visualizerTextKey),
        Fields::member("visualizerTailKey", &EffectFaceConfig::visualizerTailKey),
        Fields::member("faceWidth", &EffectFaceConfig::faceWidth, FieldBounds::nonNegative()),
        Fields::member("faceHeight", &EffectFaceConfig::faceHeight, FieldBounds::nonNegative()),
        Fields::member("visualizerHeight", &EffectFaceConfig::visualizerHeight, FieldBounds::nonNegative()),
        Fields::member("knobLabelHeight", &EffectFaceConfig::knobLabelHeight, FieldBounds::nonNegative()),
        Fields::member("nodeRadius", &EffectFaceConfig::nodeRadius, FieldBounds::nonNegative()),
        Fields::member("nodeGap", &EffectFaceConfig::nodeGap, FieldBounds::nonNegative()),
        Fields::member("selectionWidth", &EffectFaceConfig::selectionWidth, FieldBounds::nonNegative()),
    };

    return table;
}
