/*
  ==============================================================================

    RoutingStripConfig.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Core/Reflection/FieldTable.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/** Style and layout data for a RoutingStripComponent; every size is in pixels at the 1300x746 reference. */
class RoutingStripConfig
{
public:
    /**
        @param slotBackgroundKey Key for a slot's fill.
        @param slotOutlineKey    Key for a slot's outline.
        @param slotTextKey       Key for a slot's label.
        @param focusKey          Key for the outline of the slot the keyboard is on.
        @param cableKey          Key for a cable.
        @param cableDeleteKey    Key for a cable about to be deleted.
        @param nodeKey           Key for a generator's output node.
        @param dotKey            Key for a slot's connection dot.
        @param nodeSize          The output node's diameter.
        @param bridgeWidth       The gap the cables cross.
        @param dotColumnWidth    The column of dots left of a slot.
        @param slotWidth         A slot's width.
        @param slotHeight        A slot's height.
        @param slotGap           The gap between two slots, which falls when the tab is short.
        @param dotSize           A connection dot's diameter.
        @param dotGap            The gap between two dots.
        @param rightGap          The gap between a slot and the scroll bar.
        @param cableWidth        A cable's stroke.
        @param slotOutlineWidth  A slot's outline stroke.
    */
    RoutingStripConfig(ConfigKeys::StateColorType slotBackgroundKey, ConfigKeys::StateColorType slotOutlineKey,
                       ConfigKeys::StateColorType slotTextKey, ConfigKeys::StateColorType focusKey,
                       ConfigKeys::StateColorType cableKey, ConfigKeys::StateColorType cableDeleteKey,
                       ConfigKeys::StateColorType nodeKey, ConfigKeys::StateColorType dotKey,
                       int nodeSize, int bridgeWidth, int dotColumnWidth, int slotWidth, int slotHeight, int slotGap,
                       int dotSize, int dotGap, int rightGap, float cableWidth, float slotOutlineWidth)
        : slotBackgroundKey(slotBackgroundKey), slotOutlineKey(slotOutlineKey), slotTextKey(slotTextKey), focusKey(focusKey),
          cableKey(cableKey), cableDeleteKey(cableDeleteKey), nodeKey(nodeKey), dotKey(dotKey),
          nodeSize(nodeSize), bridgeWidth(bridgeWidth), dotColumnWidth(dotColumnWidth), slotWidth(slotWidth),
          slotHeight(slotHeight), slotGap(slotGap), dotSize(dotSize), dotGap(dotGap), rightGap(rightGap),
          cableWidth(cableWidth), slotOutlineWidth(slotOutlineWidth)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getSlotBackgroundKey() const { return slotBackgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getSlotOutlineKey()    const { return slotOutlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getSlotTextKey()       const { return slotTextKey; }
    [[nodiscard]] ConfigKeys::StateColorType getFocusKey()          const { return focusKey; }
    [[nodiscard]] ConfigKeys::StateColorType getCableKey()          const { return cableKey; }
    [[nodiscard]] ConfigKeys::StateColorType getCableDeleteKey()    const { return cableDeleteKey; }
    [[nodiscard]] ConfigKeys::StateColorType getNodeKey()           const { return nodeKey; }
    [[nodiscard]] ConfigKeys::StateColorType getDotKey()            const { return dotKey; }
    [[nodiscard]] int getNodeSize()       const { return nodeSize; }
    [[nodiscard]] int getBridgeWidth()    const { return bridgeWidth; }
    [[nodiscard]] int getDotColumnWidth() const { return dotColumnWidth; }
    [[nodiscard]] int getSlotWidth()      const { return slotWidth; }
    [[nodiscard]] int getSlotHeight()     const { return slotHeight; }
    [[nodiscard]] int getSlotGap()        const { return slotGap; }
    [[nodiscard]] int getDotSize()        const { return dotSize; }
    [[nodiscard]] int getDotGap()         const { return dotGap; }
    [[nodiscard]] int getRightGap()       const { return rightGap; }
    [[nodiscard]] float getCableWidth()   const { return cableWidth; }
    [[nodiscard]] float getSlotOutlineWidth() const { return slotOutlineWidth; }

    /** The strip's whole width: the node, the bridge, the dots, a slot and the gap. */
    [[nodiscard]] int getTotalWidth() const { return nodeSize + bridgeWidth + dotColumnWidth + slotWidth + rightGap; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const RoutingStripConfig&) const = default;

    /** This config's fields, by name. */
    [[nodiscard]] static const FieldTable<RoutingStripConfig>& describeFields()
    {
        static const FieldTable<RoutingStripConfig> table {
            Fields::member("slotBackgroundKey", &RoutingStripConfig::slotBackgroundKey),
            Fields::member("slotOutlineKey", &RoutingStripConfig::slotOutlineKey),
            Fields::member("slotTextKey", &RoutingStripConfig::slotTextKey),
            Fields::member("focusKey", &RoutingStripConfig::focusKey),
            Fields::member("cableKey", &RoutingStripConfig::cableKey),
            Fields::member("cableDeleteKey", &RoutingStripConfig::cableDeleteKey),
            Fields::member("nodeKey", &RoutingStripConfig::nodeKey),
            Fields::member("dotKey", &RoutingStripConfig::dotKey),
            Fields::member("nodeSize", &RoutingStripConfig::nodeSize),
            Fields::member("bridgeWidth", &RoutingStripConfig::bridgeWidth),
            Fields::member("dotColumnWidth", &RoutingStripConfig::dotColumnWidth),
            Fields::member("slotWidth", &RoutingStripConfig::slotWidth),
            Fields::member("slotHeight", &RoutingStripConfig::slotHeight),
            Fields::member("slotGap", &RoutingStripConfig::slotGap),
            Fields::member("dotSize", &RoutingStripConfig::dotSize),
            Fields::member("dotGap", &RoutingStripConfig::dotGap),
            Fields::member("rightGap", &RoutingStripConfig::rightGap),
            Fields::member("cableWidth", &RoutingStripConfig::cableWidth),
            Fields::member("slotOutlineWidth", &RoutingStripConfig::slotOutlineWidth),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType slotBackgroundKey, slotOutlineKey, slotTextKey, focusKey;
    ConfigKeys::StateColorType cableKey, cableDeleteKey, nodeKey, dotKey;
    int nodeSize, bridgeWidth, dotColumnWidth, slotWidth, slotHeight, slotGap, dotSize, dotGap, rightGap;
    float cableWidth, slotOutlineWidth;
};
