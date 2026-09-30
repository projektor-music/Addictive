/*
  ==============================================================================

    AhdsrConfig.h
    Created: 23 Aug 2026 3:24:11pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Layout data for an AhdsrComponent, the anchor amplitude envelope card.

    Holds its children's keys rather than their configs -- the graph, the knobs, both value-readout
    variants and the stage-name labels -- which is what keeps this file free of any ConfigFactory
    include and so free of the circular dependency that would otherwise follow. It carries the
    panel key the same way, so the card takes one key rather than two.

    Two draggable-label keys and not one, because the four times display as milliseconds and sustain
    displays as decibels: the two differ in decimal places and in drag sensitivity, which are
    per-key properties.

    No colours of its own. The card's shell colours live on its PanelConfig, and every child resolves
    its own key -- so there is deliberately nothing here for a colour field to duplicate.

    Proportions are ratios rather than pixel counts, so the split survives the card being given a
    different size. Spacing, by contrast, belongs to the box model: this file says how the card
    DIVIDES, and the edge keys say how far things sit apart.
*/
class AhdsrConfig
{
public:
    /**
        @param panelKey        Key for the card's own panel shell.
        @param graphKey        Key for the editable envelope graph across the card's top.
        @param knobKey         Key shared by all five stage knobs.
        @param timeFieldKey    Key for the four millisecond value readouts.
        @param sustainFieldKey Key for the sustain readout, which shows decibels instead.
        @param descriptorKey   Key shared by the five stage-name labels.
        @param scrollBarKey    Key for the time-axis scrollbar sitting between the graph and the
                               knob row.
        @param graphHeightRatio Share of the card's content height given to the graph, 0..1. The knob
                                row takes the remainder.
        @param stageNameHeight  Pixel height of a stage-name label inside a knob column.
        @param stageValueHeight Pixel height of a value readout inside a knob column.
        @param scrollBarHeight  Pixel height of the scrollbar's strip. Taller than the bar it draws:
                                the surplus is grab area, which is the point of it.
        @param fixedWidth      Pixel width the card keeps on that axis, or std::nullopt if it flexes.
        @param fixedHeight     Pixel height, same rule as fixedWidth.
        @param paddingKey      Key for the card's padding -- the band inside its border that the
                               graph and knob row are laid out within -- or std::nullopt for none.
    */
    AhdsrConfig(ConfigKeys::PanelType panelKey, ConfigKeys::AhdsrGraphType graphKey,
                ConfigKeys::KnobType knobKey, ConfigKeys::TextLabelDraggableType timeFieldKey,
                ConfigKeys::TextLabelDraggableType sustainFieldKey,
                ConfigKeys::TextLabelStaticType descriptorKey,
                ConfigKeys::ScrollBarHorizontalType scrollBarKey,
                float graphHeightRatio, int stageNameHeight, int stageValueHeight, int scrollBarHeight,
                std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : panelKey(panelKey), graphKey(graphKey), knobKey(knobKey),
          timeFieldKey(timeFieldKey), sustainFieldKey(sustainFieldKey), descriptorKey(descriptorKey),
          scrollBarKey(scrollBarKey),
          graphHeightRatio(graphHeightRatio), stageNameHeight(stageNameHeight), stageValueHeight(stageValueHeight),
          scrollBarHeight(scrollBarHeight),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType                getPanelKey()        const { return panelKey; }
    [[nodiscard]] ConfigKeys::AhdsrGraphType           getGraphKey()        const { return graphKey; }
    [[nodiscard]] ConfigKeys::KnobType                 getKnobKey()         const { return knobKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType   getTimeFieldKey()    const { return timeFieldKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType   getSustainFieldKey() const { return sustainFieldKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType      getDescriptorKey()   const { return descriptorKey; }
    [[nodiscard]] ConfigKeys::ScrollBarHorizontalType  getScrollBarKey()    const { return scrollBarKey; }
    [[nodiscard]] float getGraphHeightRatio() const { return graphHeightRatio; }
    [[nodiscard]] int   getStageNameHeight()  const { return stageNameHeight; }
    [[nodiscard]] int   getStageValueHeight() const { return stageValueHeight; }
    [[nodiscard]] int   getScrollBarHeight()  const { return scrollBarHeight; }
    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const AhdsrConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<AhdsrConfig>& describeFields()
    {
        static const FieldTable<AhdsrConfig> table {
            Fields::member("panelKey", &AhdsrConfig::panelKey),
            Fields::member("graphKey", &AhdsrConfig::graphKey),
            Fields::member("knobKey", &AhdsrConfig::knobKey),
            Fields::member("timeFieldKey", &AhdsrConfig::timeFieldKey),
            Fields::member("sustainFieldKey", &AhdsrConfig::sustainFieldKey),
            Fields::member("descriptorKey", &AhdsrConfig::descriptorKey),
            Fields::member("scrollBarKey", &AhdsrConfig::scrollBarKey),
            Fields::member("graphHeightRatio", &AhdsrConfig::graphHeightRatio, FieldBounds::nonNegative()),
            Fields::member("stageNameHeight", &AhdsrConfig::stageNameHeight, FieldBounds::nonNegative()),
            Fields::member("stageValueHeight", &AhdsrConfig::stageValueHeight, FieldBounds::nonNegative()),
            Fields::member("scrollBarHeight", &AhdsrConfig::scrollBarHeight, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &AhdsrConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &AhdsrConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &AhdsrConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::PanelType panelKey;
    ConfigKeys::AhdsrGraphType graphKey;
    ConfigKeys::KnobType knobKey;
    ConfigKeys::TextLabelDraggableType timeFieldKey;
    ConfigKeys::TextLabelDraggableType sustainFieldKey;
    ConfigKeys::TextLabelStaticType descriptorKey;
    ConfigKeys::ScrollBarHorizontalType scrollBarKey;
    float graphHeightRatio;
    int   stageNameHeight;
    int   stageValueHeight;
    int   scrollBarHeight;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
