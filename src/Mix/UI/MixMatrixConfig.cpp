/*
  ==============================================================================

    MixMatrixConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MixMatrixConfig.h"

//==============================================================================

const FieldTable<MixMatrixConfig>& MixMatrixConfig::describeFields()
{
    static const FieldTable<MixMatrixConfig> table {
        Fields::member("fieldKey", &MixMatrixConfig::fieldKey),
        Fields::member("buttonKey", &MixMatrixConfig::buttonKey),
        Fields::member("modTintKey", &MixMatrixConfig::modTintKey),
        Fields::member("outputTintKey", &MixMatrixConfig::outputTintKey),
        Fields::member("labelKey", &MixMatrixConfig::labelKey),
        Fields::member("modeMenuKey", &MixMatrixConfig::modeMenuKey),
        Fields::member("glowKey", &MixMatrixConfig::glowKey),
        Fields::member("tintOpacity", &MixMatrixConfig::tintOpacity),
        Fields::member("glowOpacity", &MixMatrixConfig::glowOpacity),
        Fields::member("cardInset", &MixMatrixConfig::cardInset),
        Fields::member("labelWidth", &MixMatrixConfig::labelWidth),
        Fields::member("headerHeight", &MixMatrixConfig::headerHeight),
        Fields::member("rowHeight", &MixMatrixConfig::rowHeight),
        Fields::member("rowGap", &MixMatrixConfig::rowGap),
        Fields::member("rowInnerGap", &MixMatrixConfig::rowInnerGap),
        Fields::member("cellSideInset", &MixMatrixConfig::cellSideInset),
        Fields::member("detuneKnobSize", &MixMatrixConfig::detuneKnobSize),
        Fields::member("detuneKnobKey", &MixMatrixConfig::detuneKnobKey),
        Fields::member("popupPanelKey", &MixMatrixConfig::popupPanelKey),
        Fields::member("popupLabelKey", &MixMatrixConfig::popupLabelKey),
        Fields::member("popupFieldKey", &MixMatrixConfig::popupFieldKey),
        Fields::member("popupWidth", &MixMatrixConfig::popupWidth),
        Fields::member("popupHeight", &MixMatrixConfig::popupHeight),
        Fields::member("popupPadding", &MixMatrixConfig::popupPadding),
        Fields::member("popupRowHeight", &MixMatrixConfig::popupRowHeight),
        Fields::member("popupRowGap", &MixMatrixConfig::popupRowGap),
        Fields::member("popupLabelWidth", &MixMatrixConfig::popupLabelWidth),
        Fields::member("popupLabelGap", &MixMatrixConfig::popupLabelGap),
        Fields::member("diagonalTintKey", &MixMatrixConfig::diagonalTintKey),
        Fields::member("emptyLabelKey", &MixMatrixConfig::emptyLabelKey),
        Fields::member("diagonalTintOpacity", &MixMatrixConfig::diagonalTintOpacity),
        Fields::member("backgroundKey", &MixMatrixConfig::backgroundKey),
        Fields::member("outlineKey", &MixMatrixConfig::outlineKey),
        Fields::member("arrowKey", &MixMatrixConfig::arrowKey),
        Fields::member("groupHeaderHeight", &MixMatrixConfig::groupHeaderHeight),
        Fields::member("dividerWidth", &MixMatrixConfig::dividerWidth),
        Fields::member("arrowWidth", &MixMatrixConfig::arrowWidth),
        Fields::member("arrowHeight", &MixMatrixConfig::arrowHeight),
        Fields::member("countFieldKey", &MixMatrixConfig::countFieldKey),
        Fields::member("disabledOpacity", &MixMatrixConfig::disabledOpacity),
    };

    return table;
}
