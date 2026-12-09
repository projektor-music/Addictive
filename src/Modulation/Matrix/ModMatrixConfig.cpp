/*
  ==============================================================================

    ModMatrixConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModMatrixConfig.h"

//==============================================================================

const FieldTable<ModMatrixConfig>& ModMatrixConfig::describeFields()
{
    static const FieldTable<ModMatrixConfig> table {
        Fields::member("viewportKey", &ModMatrixConfig::viewportKey),
        Fields::member("bodyViewportKey", &ModMatrixConfig::bodyViewportKey),
        Fields::member("emptyLabelKey", &ModMatrixConfig::emptyLabelKey),
        Fields::member("stripBackgroundKey", &ModMatrixConfig::stripBackgroundKey),
        Fields::member("stripOutlineKey", &ModMatrixConfig::stripOutlineKey),
        Fields::member("stripNameKey", &ModMatrixConfig::stripNameKey),
        Fields::member("bypassKey", &ModMatrixConfig::bypassKey),
        Fields::member("deleteKey", &ModMatrixConfig::deleteKey),
        Fields::member("amountLabelKey", &ModMatrixConfig::amountLabelKey),
        Fields::member("amountFieldKey", &ModMatrixConfig::amountFieldKey),
        Fields::member("blockNameKey", &ModMatrixConfig::blockNameKey),
        Fields::member("blockDepthKey", &ModMatrixConfig::blockDepthKey),
        Fields::member("blockPolarityKey", &ModMatrixConfig::blockPolarityKey),
        Fields::member("blockRemoveKey", &ModMatrixConfig::blockRemoveKey),
        Fields::member("blockPaddingKey", &ModMatrixConfig::blockPaddingKey),
        Fields::member("addMenuKey", &ModMatrixConfig::addMenuKey),
        Fields::member("analyzerBackgroundKey", &ModMatrixConfig::analyzerBackgroundKey),
        Fields::member("analyzerBaseKey", &ModMatrixConfig::analyzerBaseKey),
        Fields::member("analyzerLiveKey", &ModMatrixConfig::analyzerLiveKey),
        Fields::member("contentInset", &ModMatrixConfig::contentInset, FieldBounds::nonNegative()),
        Fields::member("stripWidth", &ModMatrixConfig::stripWidth, FieldBounds::nonNegative()),
        Fields::member("stripInset", &ModMatrixConfig::stripInset, FieldBounds::nonNegative()),
        Fields::member("nameHeight", &ModMatrixConfig::nameHeight, FieldBounds::nonNegative()),
        Fields::member("sectionGap", &ModMatrixConfig::sectionGap, FieldBounds::nonNegative()),
        Fields::member("blockHeight", &ModMatrixConfig::blockHeight, FieldBounds::nonNegative()),
        Fields::member("blockGap", &ModMatrixConfig::blockGap, FieldBounds::nonNegative()),
        Fields::member("controlHeight", &ModMatrixConfig::controlHeight, FieldBounds::nonNegative()),
        Fields::member("labelHeight", &ModMatrixConfig::labelHeight, FieldBounds::nonNegative()),
        Fields::member("addCardHeight", &ModMatrixConfig::addCardHeight, FieldBounds::nonNegative()),
        Fields::member("addParameterSize", &ModMatrixConfig::addParameterSize, FieldBounds::nonNegative()),
        Fields::member("bottomStageHeight", &ModMatrixConfig::bottomStageHeight, FieldBounds::nonNegative()),
        Fields::member("analyzerWidth", &ModMatrixConfig::analyzerWidth, FieldBounds::nonNegative()),
        Fields::member("analyzerLineWidth", &ModMatrixConfig::analyzerLineWidth, FieldBounds { 0.0, 10.0 }),
        Fields::member("outlineWidth", &ModMatrixConfig::outlineWidth, FieldBounds { 0.0, 10.0 }),
        Fields::member("blockFillOpacity", &ModMatrixConfig::blockFillOpacity, FieldBounds { 0.0, 1.0 }),
        Fields::member("highlightOpacity", &ModMatrixConfig::highlightOpacity, FieldBounds { 0.0, 1.0 }),
        Fields::member("bypassedAlpha", &ModMatrixConfig::bypassedAlpha, FieldBounds { 0.0, 1.0 }),
    };

    return table;
}
