/*
  ==============================================================================

    CurveEditorConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "CurveEditorConfig.h"

//==============================================================================

const FieldTable<CurveEditorConfig>& CurveEditorConfig::describeFields()
{
    static const FieldTable<CurveEditorConfig> table {
        Fields::member("backgroundKey", &CurveEditorConfig::backgroundKey),
        Fields::member("outlineKey", &CurveEditorConfig::outlineKey),
        Fields::member("gridKey", &CurveEditorConfig::gridKey),
        Fields::member("curveKey", &CurveEditorConfig::curveKey),
        Fields::member("handleKey", &CurveEditorConfig::handleKey),
        Fields::member("bendHandleKey", &CurveEditorConfig::bendHandleKey),
        Fields::member("outlineWidth", &CurveEditorConfig::outlineWidth, FieldBounds::nonNegative()),
        Fields::member("gridWidth", &CurveEditorConfig::gridWidth, FieldBounds::nonNegative()),
        Fields::member("curveThickness", &CurveEditorConfig::curveThickness, FieldBounds::nonNegative()),
        Fields::member("curveFillOpacity", &CurveEditorConfig::curveFillOpacity),
        Fields::member("handleRadius", &CurveEditorConfig::handleRadius, FieldBounds::nonNegative()),
        Fields::member("bendHandleRadius", &CurveEditorConfig::bendHandleRadius, FieldBounds::nonNegative()),
        Fields::member("grabRadius", &CurveEditorConfig::grabRadius, FieldBounds::nonNegative()),
        Fields::member("curveResolution", &CurveEditorConfig::curveResolution),
        Fields::member("snapGridKey", &CurveEditorConfig::snapGridKey),
        Fields::member("snapGridWidth", &CurveEditorConfig::snapGridWidth, FieldBounds::nonNegative()),
        Fields::member("snapGridOpacity", &CurveEditorConfig::snapGridOpacity),
        Fields::member("gridStripHeight", &CurveEditorConfig::gridStripHeight, FieldBounds::nonNegative()),
        Fields::member("divisionFieldKey", &CurveEditorConfig::divisionFieldKey),
        Fields::member("snapToggleKey", &CurveEditorConfig::snapToggleKey),
        Fields::member("marginKey", &CurveEditorConfig::marginKey),
        Fields::member("paddingKey", &CurveEditorConfig::paddingKey),
        Fields::member("labelKey", &CurveEditorConfig::labelKey),
        Fields::member("labelHeight", &CurveEditorConfig::labelHeight, FieldBounds::nonNegative()),
    };

    return table;
}
