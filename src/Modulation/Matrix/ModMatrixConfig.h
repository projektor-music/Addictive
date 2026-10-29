/*
  ==============================================================================

    ModMatrixConfig.h
    Created: 24 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================
/**
    Style and layout data for the Mod Matrix tab: its scrolling row of two-stage cards and their modulator blocks.

    One config for the whole tab, because the card, block and meter exist only inside it.
*/
class ModMatrixConfig
{
public:
    /**
        @param viewportKey           Key for the tab's sideways-scrolling card row.
        @param bodyViewportKey       Key for a card's scrolling list of modulator blocks.
        @param emptyLabelKey         Key for the one line the tab shows when nothing is modulated.
        @param stripBackgroundKey    Key for a card's fill.
        @param stripOutlineKey       Key for a card's outline and its divider.
        @param stripNameKey          Key for the label naming a card's target.
        @param bypassKey             Key for a card's latching bypass button.
        @param deleteKey             Key for a card's delete button.
        @param amountLabelKey        Key for the label above a card's amount field.
        @param amountFieldKey        Key for a card's drag-and-type amount field.
        @param blockNameKey          Key for a block's modulator name.
        @param blockDepthKey         Key for a block's depth field.
        @param blockPolarityKey      Key for a block's latching polarity button.
        @param blockRemoveKey        Key for a block's remove button.
        @param blockPaddingKey       Key for the padding inside a block's outline.
        @param addMenuKey            Key for the add-modulator and add-parameter dropdowns.
        @param analyzerBackgroundKey Key for the meter's fill.
        @param analyzerBaseKey       Key for the meter's base line.
        @param analyzerLiveKey       Key for the meter's live line.
        @param contentInset          Pixel inset between the tab's edges and its card row.
        @param stripWidth            Pixel width of one card; two cards sit contentInset apart.
        @param stripInset            Pixel inset from a card's edge to its contents, outline included.
        @param nameHeight            Pixel height of a card's name, up to four lines.
        @param sectionGap            Pixel gap between a card's sections, and between a block's two rows and two controls.
        @param blockHeight           Pixel height of one modulator block.
        @param blockGap              Pixel gap between two blocks, and above the add-modulator card.
        @param controlHeight         Pixel height of every field and button on a card.
        @param labelHeight           Pixel height of the amount label.
        @param addCardHeight         Pixel height of the add-modulator card.
        @param addParameterSize      Pixel side of the square add-parameter card.
        @param bottomStageHeight     Pixel height of the bottom stage holding the meter, amount, bypass and delete.
        @param analyzerWidth         Pixel width of the meter.
        @param analyzerLineWidth     Thickness of the meter's base and live lines.
        @param outlineWidth          Thickness of a card's, a block's and the divider's outline.
        @param blockFillOpacity      Opacity of a block's accent tint, 0..1.
        @param highlightOpacity      Opacity of a hovered block's range bar on the meter, 0..1.
        @param bypassedAlpha         Opacity of a bypassed card, 0..1.
    */
    ModMatrixConfig(ConfigKeys::ViewportHorizontalType viewportKey, ConfigKeys::ViewportVerticalType bodyViewportKey,
                    ConfigKeys::TextLabelStaticType emptyLabelKey, ConfigKeys::StateColorType stripBackgroundKey,
                    ConfigKeys::StateColorType stripOutlineKey, ConfigKeys::TextLabelStaticType stripNameKey,
                    ConfigKeys::ButtonTextType bypassKey, ConfigKeys::ButtonIconType deleteKey,
                    ConfigKeys::TextLabelStaticType amountLabelKey,
                    ConfigKeys::TextLabelDraggableType amountFieldKey, ConfigKeys::TextLabelStaticType blockNameKey,
                    ConfigKeys::TextLabelDraggableType blockDepthKey, ConfigKeys::ButtonTextType blockPolarityKey,
                    ConfigKeys::ButtonIconType blockRemoveKey, ConfigKeys::EdgeType blockPaddingKey,
                    ConfigKeys::MenuDropdownType addMenuKey, ConfigKeys::StateColorType analyzerBackgroundKey,
                    ConfigKeys::StateColorType analyzerBaseKey, ConfigKeys::StateColorType analyzerLiveKey,
                    int contentInset, int stripWidth, int stripInset, int nameHeight, int sectionGap,
                    int blockHeight, int blockGap, int controlHeight, int labelHeight, int addCardHeight,
                    int addParameterSize, int bottomStageHeight, int analyzerWidth, float analyzerLineWidth,
                    float outlineWidth, float blockFillOpacity, float highlightOpacity, float bypassedAlpha)
        : viewportKey(viewportKey), bodyViewportKey(bodyViewportKey), emptyLabelKey(emptyLabelKey),
          stripBackgroundKey(stripBackgroundKey), stripOutlineKey(stripOutlineKey), stripNameKey(stripNameKey),
          bypassKey(bypassKey), deleteKey(deleteKey), amountLabelKey(amountLabelKey), amountFieldKey(amountFieldKey),
          blockNameKey(blockNameKey), blockDepthKey(blockDepthKey), blockPolarityKey(blockPolarityKey),
          blockRemoveKey(blockRemoveKey), blockPaddingKey(blockPaddingKey), addMenuKey(addMenuKey),
          analyzerBackgroundKey(analyzerBackgroundKey), analyzerBaseKey(analyzerBaseKey),
          analyzerLiveKey(analyzerLiveKey), contentInset(contentInset), stripWidth(stripWidth),
          stripInset(stripInset), nameHeight(nameHeight), sectionGap(sectionGap), blockHeight(blockHeight),
          blockGap(blockGap), controlHeight(controlHeight), labelHeight(labelHeight), addCardHeight(addCardHeight),
          addParameterSize(addParameterSize), bottomStageHeight(bottomStageHeight), analyzerWidth(analyzerWidth),
          analyzerLineWidth(analyzerLineWidth), outlineWidth(outlineWidth), blockFillOpacity(blockFillOpacity),
          highlightOpacity(highlightOpacity), bypassedAlpha(bypassedAlpha)
    {
    }

    [[nodiscard]] ConfigKeys::ViewportHorizontalType getViewportKey() const { return viewportKey; }
    [[nodiscard]] ConfigKeys::ViewportVerticalType   getBodyViewportKey() const { return bodyViewportKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getEmptyLabelKey() const { return emptyLabelKey; }
    [[nodiscard]] ConfigKeys::StateColorType         getStripBackgroundKey() const { return stripBackgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType         getStripOutlineKey() const { return stripOutlineKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getStripNameKey() const { return stripNameKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType         getBypassKey() const { return bypassKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType         getDeleteKey() const { return deleteKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getAmountLabelKey() const { return amountLabelKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getAmountFieldKey() const { return amountFieldKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getBlockNameKey() const { return blockNameKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getBlockDepthKey() const { return blockDepthKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType         getBlockPolarityKey() const { return blockPolarityKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType         getBlockRemoveKey() const { return blockRemoveKey; }
    [[nodiscard]] ConfigKeys::EdgeType               getBlockPaddingKey() const { return blockPaddingKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType       getAddMenuKey() const { return addMenuKey; }
    [[nodiscard]] ConfigKeys::StateColorType         getAnalyzerBackgroundKey() const { return analyzerBackgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType         getAnalyzerBaseKey() const { return analyzerBaseKey; }
    [[nodiscard]] ConfigKeys::StateColorType         getAnalyzerLiveKey() const { return analyzerLiveKey; }
    [[nodiscard]] int                                getContentInset() const { return contentInset; }
    [[nodiscard]] int                                getStripWidth() const { return stripWidth; }
    [[nodiscard]] int                                getStripInset() const { return stripInset; }
    [[nodiscard]] int                                getNameHeight() const { return nameHeight; }
    [[nodiscard]] int                                getSectionGap() const { return sectionGap; }
    [[nodiscard]] int                                getBlockHeight() const { return blockHeight; }
    [[nodiscard]] int                                getBlockGap() const { return blockGap; }
    [[nodiscard]] int                                getControlHeight() const { return controlHeight; }
    [[nodiscard]] int                                getLabelHeight() const { return labelHeight; }
    [[nodiscard]] int                                getAddCardHeight() const { return addCardHeight; }
    [[nodiscard]] int                                getAddParameterSize() const { return addParameterSize; }
    [[nodiscard]] int                                getBottomStageHeight() const { return bottomStageHeight; }
    [[nodiscard]] int                                getAnalyzerWidth() const { return analyzerWidth; }
    [[nodiscard]] float                              getAnalyzerLineWidth() const { return analyzerLineWidth; }
    [[nodiscard]] float                              getOutlineWidth() const { return outlineWidth; }
    [[nodiscard]] float                              getBlockFillOpacity() const { return blockFillOpacity; }
    [[nodiscard]] float                              getHighlightOpacity() const { return highlightOpacity; }
    [[nodiscard]] float                              getBypassedAlpha() const { return bypassedAlpha; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const ModMatrixConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ModMatrixConfig>& describeFields()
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

private:
    ConfigKeys::ViewportHorizontalType viewportKey;
    ConfigKeys::ViewportVerticalType bodyViewportKey;
    ConfigKeys::TextLabelStaticType emptyLabelKey;
    ConfigKeys::StateColorType stripBackgroundKey;
    ConfigKeys::StateColorType stripOutlineKey;
    ConfigKeys::TextLabelStaticType stripNameKey;
    ConfigKeys::ButtonTextType bypassKey;
    ConfigKeys::ButtonIconType deleteKey;
    ConfigKeys::TextLabelStaticType amountLabelKey;
    ConfigKeys::TextLabelDraggableType amountFieldKey;
    ConfigKeys::TextLabelStaticType blockNameKey;
    ConfigKeys::TextLabelDraggableType blockDepthKey;
    ConfigKeys::ButtonTextType blockPolarityKey;
    ConfigKeys::ButtonIconType blockRemoveKey;
    ConfigKeys::EdgeType blockPaddingKey;
    ConfigKeys::MenuDropdownType addMenuKey;
    ConfigKeys::StateColorType analyzerBackgroundKey;
    ConfigKeys::StateColorType analyzerBaseKey;
    ConfigKeys::StateColorType analyzerLiveKey;
    int contentInset;
    int stripWidth;
    int stripInset;
    int nameHeight;
    int sectionGap;
    int blockHeight;
    int blockGap;
    int controlHeight;
    int labelHeight;
    int addCardHeight;
    int addParameterSize;
    int bottomStageHeight;
    int analyzerWidth;
    float analyzerLineWidth;
    float outlineWidth;
    float blockFillOpacity;
    float highlightOpacity;
    float bypassedAlpha;
};
