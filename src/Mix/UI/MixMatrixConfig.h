/*
  ==============================================================================

    MixMatrixConfig.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Core/Reflection/FieldTable.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/** Style and layout data for the Mix tab's grid and its cells; every size is in pixels at the 1300x754 reference. */
class MixMatrixConfig
{
public:
    /**
        @param fieldKey         Key for a cell's value field.
        @param buttonKey        Key for a cell's mode or count box.
        @param modTintKey       Key for the tint behind the modulation half.
        @param outputTintKey    Key for the tint behind the output half.
        @param labelKey         Key for row and column labels.
        @param modeMenuKey      Key for a modulation cell's mode menu.
        @param glowKey          Key for a row's wayfinding glow.
        @param popupPanelKey    Key for the unison popup's panel.
        @param popupLabelKey    Key for a unison popup row's label.
        @param popupFieldKey    Key for a unison popup row's value.
        @param detuneKnobKey    Key for an output cell's detune knob.
        @param tintOpacity      Alpha of the two tints.
        @param glowOpacity      Alpha of the glow.
        @param cardInset        Pixels inside the card's edge on the left, top and bottom; the right side mirrors the label column instead.
        @param labelWidth       The row label column's width.
        @param headerHeight     The column label row's height.
        @param rowHeight        One row's height.
        @param rowGap           Pixels between two rows, and under the column labels.
        @param rowInnerGap      Pixels between a cell's two rows, and left of its detune knob.
        @param cellSideInset    Pixels left and right inside a cell.
        @param detuneKnobSize   The detune knob's width.
        @param popupWidth       The unison popup's width.
        @param popupHeight      The unison popup's height.
        @param popupPadding     Pixels inside the popup's edge.
        @param popupRowHeight   One popup row's height.
        @param popupRowGap      Pixels between two popup rows.
        @param popupLabelWidth  The popup's label column width.
        @param popupLabelGap    Pixels between a popup label and its value.
        @param diagonalTintKey  Key for the tint over the self-modulation cells.
        @param emptyLabelKey    Key for a row label while no generator feeds its slot.
        @param diagonalTintOpacity Alpha of the diagonal tint.
        @param backgroundKey    Key for the card's fill.
        @param outlineKey       Key for the card's outline.
        @param arrowKey         Key for the divider arrows.
        @param groupHeaderHeight The Modulation and Unison/Output header row's height.
        @param dividerWidth     The gap between the two halves, which the channel strips' gap also takes.
        @param arrowWidth       A divider arrow's width.
        @param arrowHeight      A divider arrow's height.
        @param countFieldKey    Key for an output cell's draggable voice count.
        @param disabledOpacity  The alpha of a disabled cell, label arrow or knob.
    */
    MixMatrixConfig(ConfigKeys::TextLabelDraggableType fieldKey, ConfigKeys::ButtonTextType buttonKey,
                    ConfigKeys::StateColorType modTintKey, ConfigKeys::StateColorType outputTintKey,
                    ConfigKeys::StateColorType labelKey, ConfigKeys::MenuDropdownType modeMenuKey, ConfigKeys::StateColorType glowKey,
                    ConfigKeys::PanelType popupPanelKey, ConfigKeys::TextLabelStaticType popupLabelKey,
                    ConfigKeys::TextLabelDraggableType popupFieldKey, ConfigKeys::KnobType detuneKnobKey,
                    float tintOpacity, float glowOpacity, int cardInset, int labelWidth,
                    int headerHeight, int rowHeight, int rowGap, int rowInnerGap, int cellSideInset, int detuneKnobSize,
                    int popupWidth, int popupHeight, int popupPadding, int popupRowHeight, int popupRowGap,
                    int popupLabelWidth, int popupLabelGap, ConfigKeys::StateColorType diagonalTintKey,
                    ConfigKeys::StateColorType emptyLabelKey, float diagonalTintOpacity,
                    ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey, ConfigKeys::StateColorType arrowKey,
                    int groupHeaderHeight, int dividerWidth, int arrowWidth, int arrowHeight,
                    ConfigKeys::TextLabelDraggableType countFieldKey, float disabledOpacity)
        : fieldKey(fieldKey), buttonKey(buttonKey), modTintKey(modTintKey), outputTintKey(outputTintKey),
          labelKey(labelKey), glowKey(glowKey), modeMenuKey(modeMenuKey),
          popupPanelKey(popupPanelKey), popupLabelKey(popupLabelKey), popupFieldKey(popupFieldKey),
          detuneKnobKey(detuneKnobKey), tintOpacity(tintOpacity), glowOpacity(glowOpacity),
          cardInset(cardInset), labelWidth(labelWidth), headerHeight(headerHeight),
          rowHeight(rowHeight), rowGap(rowGap), rowInnerGap(rowInnerGap), cellSideInset(cellSideInset), detuneKnobSize(detuneKnobSize),
          popupWidth(popupWidth), popupHeight(popupHeight), popupPadding(popupPadding), popupRowHeight(popupRowHeight),
          popupRowGap(popupRowGap), popupLabelWidth(popupLabelWidth), popupLabelGap(popupLabelGap),
          diagonalTintKey(diagonalTintKey), emptyLabelKey(emptyLabelKey), diagonalTintOpacity(diagonalTintOpacity),
          backgroundKey(backgroundKey), outlineKey(outlineKey), arrowKey(arrowKey), groupHeaderHeight(groupHeaderHeight),
          dividerWidth(dividerWidth), arrowWidth(arrowWidth), arrowHeight(arrowHeight),
          countFieldKey(countFieldKey), disabledOpacity(disabledOpacity)
    {
    }

    [[nodiscard]] ConfigKeys::TextLabelDraggableType getFieldKey() const { return fieldKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType getButtonKey()        const { return buttonKey; }
    [[nodiscard]] ConfigKeys::StateColorType getModTintKey()       const { return modTintKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutputTintKey()    const { return outputTintKey; }
    [[nodiscard]] ConfigKeys::StateColorType getLabelKey()         const { return labelKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getModeMenuKey()    const { return modeMenuKey; }
    [[nodiscard]] ConfigKeys::StateColorType getGlowKey()          const { return glowKey; }
    [[nodiscard]] ConfigKeys::PanelType getPopupPanelKey()              const { return popupPanelKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getPopupLabelKey()    const { return popupLabelKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getPopupFieldKey() const { return popupFieldKey; }
    [[nodiscard]] ConfigKeys::KnobType getDetuneKnobKey()               const { return detuneKnobKey; }
    [[nodiscard]] float getTintOpacity() const { return tintOpacity; }
    [[nodiscard]] float getGlowOpacity() const { return glowOpacity; }
    [[nodiscard]] int getCardInset()      const { return cardInset; }
    [[nodiscard]] int getLabelWidth()     const { return labelWidth; }
    [[nodiscard]] int getHeaderHeight()   const { return headerHeight; }
    [[nodiscard]] int getRowHeight()      const { return rowHeight; }
    [[nodiscard]] int getRowGap()         const { return rowGap; }
    [[nodiscard]] int getRowInnerGap()    const { return rowInnerGap; }
    [[nodiscard]] int getCellSideInset()  const { return cellSideInset; }
    [[nodiscard]] int getDetuneKnobSize() const { return detuneKnobSize; }
    [[nodiscard]] int getPopupWidth()      const { return popupWidth; }
    [[nodiscard]] int getPopupHeight()     const { return popupHeight; }
    [[nodiscard]] int getPopupPadding()    const { return popupPadding; }
    [[nodiscard]] int getPopupRowHeight()  const { return popupRowHeight; }
    [[nodiscard]] int getPopupRowGap()     const { return popupRowGap; }
    [[nodiscard]] int getPopupLabelWidth() const { return popupLabelWidth; }
    [[nodiscard]] int getPopupLabelGap()   const { return popupLabelGap; }

    /** The tint behind the modulation half's self-modulation cells, and its opacity. */
    [[nodiscard]] ConfigKeys::StateColorType getDiagonalTintKey() const { return diagonalTintKey; }
    [[nodiscard]] float getDiagonalTintOpacity()                 const { return diagonalTintOpacity; }

    /** A row label's colour while no generator feeds its slot. */
    [[nodiscard]] ConfigKeys::StateColorType getEmptyLabelKey()   const { return emptyLabelKey; }

    /** The card's fill and outline, and the divider arrows' colour. */
    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getArrowKey()      const { return arrowKey; }

    [[nodiscard]] int getGroupHeaderHeight() const { return groupHeaderHeight; }
    [[nodiscard]] int getDividerWidth()      const { return dividerWidth; }
    [[nodiscard]] int getArrowWidth()        const { return arrowWidth; }
    [[nodiscard]] int getArrowHeight()       const { return arrowHeight; }

    [[nodiscard]] ConfigKeys::TextLabelDraggableType getCountFieldKey() const { return countFieldKey; }
    [[nodiscard]] float getDisabledOpacity()                           const { return disabledOpacity; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const MixMatrixConfig&) const = default;

    /** This config's fields, by name. */
    [[nodiscard]] static const FieldTable<MixMatrixConfig>& describeFields()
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

private:
    ConfigKeys::TextLabelDraggableType fieldKey;
    ConfigKeys::ButtonTextType buttonKey;
    ConfigKeys::StateColorType modTintKey, outputTintKey, labelKey, glowKey;
    ConfigKeys::MenuDropdownType modeMenuKey;
    ConfigKeys::PanelType popupPanelKey;
    ConfigKeys::TextLabelStaticType popupLabelKey;
    ConfigKeys::TextLabelDraggableType popupFieldKey;
    ConfigKeys::KnobType detuneKnobKey;
    float tintOpacity, glowOpacity;
    int cardInset, labelWidth, headerHeight, rowHeight, rowGap, rowInnerGap, cellSideInset, detuneKnobSize;
    int popupWidth, popupHeight, popupPadding, popupRowHeight, popupRowGap, popupLabelWidth, popupLabelGap;
    ConfigKeys::StateColorType diagonalTintKey, emptyLabelKey;
    float diagonalTintOpacity;
    ConfigKeys::StateColorType backgroundKey, outlineKey, arrowKey;
    int groupHeaderHeight, dividerWidth, arrowWidth, arrowHeight;
    ConfigKeys::TextLabelDraggableType countFieldKey;
    float disabledOpacity;
};
