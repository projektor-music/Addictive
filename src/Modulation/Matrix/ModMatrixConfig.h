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
    Style and layout data for the Mod Matrix tab: its scrolling row, its group labels, its strips and their blocks.

    One config for the whole tab, because the strip, block and analyzer exist only inside it.
    The block's child keys and its accent, depth, bipolar and remove widths come from `blockRowKey`'s ModulationRowConfig,
    since a block is the popup row's controls stacked in two lines.
*/
class ModMatrixConfig
{
public:
    /**
        @param viewportKey           Key for the tab's sideways-scrolling strip row.
        @param bodyViewportKey       Key for a strip's scrolling list of assignment blocks.
        @param groupLabelKey         Key for the label naming a modulator group above its strips.
        @param emptyLabelKey         Key for the one line the tab shows when nothing is modulated.
        @param stripBackgroundKey    Key for a strip's fill.
        @param stripOutlineKey       Key for a strip's outline.
        @param headerBackgroundKey   Key for the fill of a strip's header band.
        @param stripNameKey          Key for the label naming a strip's target.
        @param bypassKey             Key for a strip's latching bypass toggle.
        @param closeAllKey           Key for a strip's remove-all icon.
        @param amountLabelKey        Key for the label beside a strip's amount field.
        @param amountFieldKey        Key for a strip's drag-and-type amount field.
        @param blockRowKey           Key for the popup row config a block takes its widgets and widths from.
        @param analyzerBackgroundKey Key for the analyzer's fill.
        @param analyzerBaseKey       Key for the analyzer's base line.
        @param analyzerLiveKey       Key for the analyzer's live line.
        @param contentInset          Pixel inset between the tab's edges and its strip row.
        @param stripWidth            Pixel width of one strip.
        @param stripGap              Pixel gap between two strips of one group, and under the group accent.
        @param groupGap              Pixel gap between two groups.
        @param groupLabelHeight      Pixel height of a group's label.
        @param groupAccentHeight     Pixel height of the type-accent band under a group's label.
        @param headerHeight          Pixel height of a strip's header band.
        @param footerHeight          Pixel height of a strip's footer.
        @param amountFieldWidth      Pixel width of a strip's amount field.
        @param analyzerWidth         Pixel width of a strip's analyzer column.
        @param analyzerGap           Pixel gap between the analyzer column and the blocks.
        @param analyzerLineWidth     Thickness of the analyzer's base and live lines.
        @param blockHeight           Pixel height of one assignment block.
        @param outlineWidth          Thickness of a strip's outline.
        @param bypassedAlpha         Opacity of a bypassed strip, 0..1.
    */
    ModMatrixConfig(ConfigKeys::ViewportHorizontalType viewportKey,
                    ConfigKeys::ViewportVerticalType bodyViewportKey,
                    ConfigKeys::TextLabelStaticType groupLabelKey,
                    ConfigKeys::TextLabelStaticType emptyLabelKey,
                    ConfigKeys::StateColorType stripBackgroundKey,
                    ConfigKeys::StateColorType stripOutlineKey,
                    ConfigKeys::StateColorType headerBackgroundKey,
                    ConfigKeys::TextLabelStaticType stripNameKey,
                    ConfigKeys::ButtonTextType bypassKey,
                    ConfigKeys::ButtonIconType closeAllKey,
                    ConfigKeys::TextLabelStaticType amountLabelKey,
                    ConfigKeys::TextLabelDraggableType amountFieldKey,
                    ConfigKeys::ModulationRowType blockRowKey,
                    ConfigKeys::StateColorType analyzerBackgroundKey,
                    ConfigKeys::StateColorType analyzerBaseKey,
                    ConfigKeys::StateColorType analyzerLiveKey,
                    int contentInset, int stripWidth, int stripGap, int groupGap,
                    int groupLabelHeight, int groupAccentHeight,
                    int headerHeight, int footerHeight, int amountFieldWidth,
                    int analyzerWidth, int analyzerGap, float analyzerLineWidth,
                    int blockHeight, float outlineWidth, float bypassedAlpha)
        : viewportKey(viewportKey), bodyViewportKey(bodyViewportKey), groupLabelKey(groupLabelKey),
          emptyLabelKey(emptyLabelKey), stripBackgroundKey(stripBackgroundKey), stripOutlineKey(stripOutlineKey),
          headerBackgroundKey(headerBackgroundKey), stripNameKey(stripNameKey), bypassKey(bypassKey),
          closeAllKey(closeAllKey), amountLabelKey(amountLabelKey), amountFieldKey(amountFieldKey),
          blockRowKey(blockRowKey), analyzerBackgroundKey(analyzerBackgroundKey), analyzerBaseKey(analyzerBaseKey),
          analyzerLiveKey(analyzerLiveKey), contentInset(contentInset), stripWidth(stripWidth), stripGap(stripGap),
          groupGap(groupGap), groupLabelHeight(groupLabelHeight), groupAccentHeight(groupAccentHeight),
          headerHeight(headerHeight), footerHeight(footerHeight), amountFieldWidth(amountFieldWidth),
          analyzerWidth(analyzerWidth), analyzerGap(analyzerGap), analyzerLineWidth(analyzerLineWidth),
          blockHeight(blockHeight), outlineWidth(outlineWidth), bypassedAlpha(bypassedAlpha)
    {
    }

    [[nodiscard]] ConfigKeys::ViewportHorizontalType getViewportKey()          const { return viewportKey; }
    [[nodiscard]] ConfigKeys::ViewportVerticalType   getBodyViewportKey()      const { return bodyViewportKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getGroupLabelKey()        const { return groupLabelKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getEmptyLabelKey()        const { return emptyLabelKey; }
    [[nodiscard]] ConfigKeys::StateColorType         getStripBackgroundKey()   const { return stripBackgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType         getStripOutlineKey()      const { return stripOutlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType         getHeaderBackgroundKey()  const { return headerBackgroundKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getStripNameKey()         const { return stripNameKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType         getBypassKey()            const { return bypassKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType         getCloseAllKey()          const { return closeAllKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getAmountLabelKey()       const { return amountLabelKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getAmountFieldKey()       const { return amountFieldKey; }
    [[nodiscard]] ConfigKeys::ModulationRowType      getBlockRowKey()          const { return blockRowKey; }
    [[nodiscard]] ConfigKeys::StateColorType         getAnalyzerBackgroundKey() const { return analyzerBackgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType         getAnalyzerBaseKey()      const { return analyzerBaseKey; }
    [[nodiscard]] ConfigKeys::StateColorType         getAnalyzerLiveKey()      const { return analyzerLiveKey; }
    [[nodiscard]] int   getContentInset()      const { return contentInset; }
    [[nodiscard]] int   getStripWidth()        const { return stripWidth; }
    [[nodiscard]] int   getStripGap()          const { return stripGap; }
    [[nodiscard]] int   getGroupGap()          const { return groupGap; }
    [[nodiscard]] int   getGroupLabelHeight()  const { return groupLabelHeight; }
    [[nodiscard]] int   getGroupAccentHeight() const { return groupAccentHeight; }
    [[nodiscard]] int   getHeaderHeight()      const { return headerHeight; }
    [[nodiscard]] int   getFooterHeight()      const { return footerHeight; }
    [[nodiscard]] int   getAmountFieldWidth()  const { return amountFieldWidth; }
    [[nodiscard]] int   getAnalyzerWidth()     const { return analyzerWidth; }
    [[nodiscard]] int   getAnalyzerGap()       const { return analyzerGap; }
    [[nodiscard]] float getAnalyzerLineWidth() const { return analyzerLineWidth; }
    [[nodiscard]] int   getBlockHeight()       const { return blockHeight; }
    [[nodiscard]] float getOutlineWidth()      const { return outlineWidth; }
    [[nodiscard]] float getBypassedAlpha()     const { return bypassedAlpha; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const ModMatrixConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ModMatrixConfig>& describeFields()
    {
        static const FieldTable<ModMatrixConfig> table {
            Fields::member("viewportKey", &ModMatrixConfig::viewportKey),
            Fields::member("bodyViewportKey", &ModMatrixConfig::bodyViewportKey),
            Fields::member("groupLabelKey", &ModMatrixConfig::groupLabelKey),
            Fields::member("emptyLabelKey", &ModMatrixConfig::emptyLabelKey),
            Fields::member("stripBackgroundKey", &ModMatrixConfig::stripBackgroundKey),
            Fields::member("stripOutlineKey", &ModMatrixConfig::stripOutlineKey),
            Fields::member("headerBackgroundKey", &ModMatrixConfig::headerBackgroundKey),
            Fields::member("stripNameKey", &ModMatrixConfig::stripNameKey),
            Fields::member("bypassKey", &ModMatrixConfig::bypassKey),
            Fields::member("closeAllKey", &ModMatrixConfig::closeAllKey),
            Fields::member("amountLabelKey", &ModMatrixConfig::amountLabelKey),
            Fields::member("amountFieldKey", &ModMatrixConfig::amountFieldKey),
            Fields::member("blockRowKey", &ModMatrixConfig::blockRowKey),
            Fields::member("analyzerBackgroundKey", &ModMatrixConfig::analyzerBackgroundKey),
            Fields::member("analyzerBaseKey", &ModMatrixConfig::analyzerBaseKey),
            Fields::member("analyzerLiveKey", &ModMatrixConfig::analyzerLiveKey),
            Fields::member("contentInset", &ModMatrixConfig::contentInset, FieldBounds::nonNegative()),
            Fields::member("stripWidth", &ModMatrixConfig::stripWidth, FieldBounds::nonNegative()),
            Fields::member("stripGap", &ModMatrixConfig::stripGap, FieldBounds::nonNegative()),
            Fields::member("groupGap", &ModMatrixConfig::groupGap, FieldBounds::nonNegative()),
            Fields::member("groupLabelHeight", &ModMatrixConfig::groupLabelHeight, FieldBounds::nonNegative()),
            Fields::member("groupAccentHeight", &ModMatrixConfig::groupAccentHeight, FieldBounds::nonNegative()),
            Fields::member("headerHeight", &ModMatrixConfig::headerHeight, FieldBounds::nonNegative()),
            Fields::member("footerHeight", &ModMatrixConfig::footerHeight, FieldBounds::nonNegative()),
            Fields::member("amountFieldWidth", &ModMatrixConfig::amountFieldWidth, FieldBounds::nonNegative()),
            Fields::member("analyzerWidth", &ModMatrixConfig::analyzerWidth, FieldBounds::nonNegative()),
            Fields::member("analyzerGap", &ModMatrixConfig::analyzerGap, FieldBounds::nonNegative()),
            Fields::member("analyzerLineWidth", &ModMatrixConfig::analyzerLineWidth, FieldBounds { 0.0, 10.0 }),
            Fields::member("blockHeight", &ModMatrixConfig::blockHeight, FieldBounds::nonNegative()),
            Fields::member("outlineWidth", &ModMatrixConfig::outlineWidth, FieldBounds { 0.0, 10.0 }),
            Fields::member("bypassedAlpha", &ModMatrixConfig::bypassedAlpha, FieldBounds { 0.0, 1.0 }),
        };

        return table;
    }

private:
    ConfigKeys::ViewportHorizontalType viewportKey;
    ConfigKeys::ViewportVerticalType bodyViewportKey;
    ConfigKeys::TextLabelStaticType groupLabelKey;
    ConfigKeys::TextLabelStaticType emptyLabelKey;
    ConfigKeys::StateColorType stripBackgroundKey;
    ConfigKeys::StateColorType stripOutlineKey;
    ConfigKeys::StateColorType headerBackgroundKey;
    ConfigKeys::TextLabelStaticType stripNameKey;
    ConfigKeys::ButtonTextType bypassKey;
    ConfigKeys::ButtonIconType closeAllKey;
    ConfigKeys::TextLabelStaticType amountLabelKey;
    ConfigKeys::TextLabelDraggableType amountFieldKey;
    ConfigKeys::ModulationRowType blockRowKey;
    ConfigKeys::StateColorType analyzerBackgroundKey;
    ConfigKeys::StateColorType analyzerBaseKey;
    ConfigKeys::StateColorType analyzerLiveKey;
    int contentInset;
    int stripWidth;
    int stripGap;
    int groupGap;
    int groupLabelHeight;
    int groupAccentHeight;
    int headerHeight;
    int footerHeight;
    int amountFieldWidth;
    int analyzerWidth;
    int analyzerGap;
    float analyzerLineWidth;
    int blockHeight;
    float outlineWidth;
    float bypassedAlpha;
};
